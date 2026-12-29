"""Exercise private benchmark build selection with synthetic build products."""
from argparse import ArgumentParser
from pathlib import Path
import unittest
from unittest.mock import patch

from benchmark_case import BenchmarkCase
import toolchain as builds
from provenance import digest, output, protocol, read, save
from regression import sha256_file


class Builds(BenchmarkCase):
    def setUp(self):
        self.root = self.workspace()
        parser = ArgumentParser()
        builds.add_arguments(parser)
        args = parser.parse_args(["--cache", str(self.root / "cache"),
                                  "--base-source", str(self.root / "base"),
                                  "--candidate-source", str(self.root / "candidate")])
        args.suite, args.version = "standard", "v2"
        args.candidate_id, args.candidate_option = "a" * 40, []
        args.reference, args.base_id = "upstream", None
        args.out, args.resume = self.root / "direct", False
        self.args = args
        oid = output("git", "hash-object", "--stdin", input="fixture\n")
        for arm, revision in (("base", protocol()["upstream"]), ("candidate", args.candidate_id)):
            source = getattr(args, arm + "_source")
            files = {name: oid for name in
                     ["CMakeLists.txt", "src/mVMC/vmcmain.c", "src/StdFace/CMakeLists.txt"]}
            for name in files:
                path = source / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text("fixture\n")
            pin = source / "pin.json"
            save(pin, dict(revision=revision, files=files, submodules={}))
            setattr(args, arm + "_pin", pin)
        self.tool = self.root / "compiler"
        self.tool.write_text("fixture")
        self.tool.chmod(0o700)
        self.machine = {"cores": 4}
        self.calls = []
        for name, replacement in (("configure", self.configure), ("describe_build", self.describe),
                                  ("hardware", lambda: self.machine), ("Stored", self.stored)):
            context = patch.object(builds, name, replacement)
            context.start()
            self.addCleanup(context.stop)

    def configure(self, source, directory, settings, jobs, candidate):
        self.calls.append(candidate)
        entries = map(builds.definition_parts, settings)
        (directory / "CMakeCache.txt").write_text(
            f"CMAKE_HOME_DIRECTORY:INTERNAL={source}\nCMAKE_CACHEFILE_DIR:INTERNAL={directory}\n"
            + "".join(f"{name}:STRING={value}\n" for name, value in entries)
            + "".join(f"CMAKE_{lang}_COMPILER:FILEPATH={self.tool}\n" for lang in ("C", "CXX", "Fortran")))
        (directory / "src/mVMC").mkdir(parents=True)
        for binary in ("vmc.out", "vmcdry.out"):
            path = directory / "src/mVMC" / binary
            path.write_text(binary)
            path.chmod(0o700)
        if candidate:
            (directory / "tool").mkdir()
            for tool in builds.ANALYSIS_TOOLS:
                path = directory / "tool" / tool
                path.write_text("fixture")
                path.chmod(0o700)

    @staticmethod
    def describe(directory, environments, machine, pin_path):
        pin = read(pin_path)
        return dict(revision=pin["revision"], submodules=pin["submodules"],
                    source_digest=digest(pin["files"]),
                    binaries={name: sha256_file(directory / "src/mVMC" / name)
                              for name in ("vmc.out", "vmcdry.out")},
                    environment_id=digest(machine), linkage="fixture")

    @staticmethod
    def stored(directory, recipe_id, expected):
        plan = read(directory / "plan.json")
        return type("Control", (), dict(identity=dict(plan=digest(plan)),
                                       build=plan["base"], timer=sha256_file(builds.MEASURE)))()

    def retain(self, args):
        args.out.mkdir()
        plan = dict(base=self.describe(args.base, {}, self.machine, args.base_pin), tag=args.out.name)
        save(args.out / "plan.json", plan)
        save(args.out / "retained.json", dict(plan=digest(plan)))
        builds.remember(args, args.out)

    def test_cpu_suite_build_identity(self):
        cache = self.root / "CMakeCache.txt"
        cache.write_text("Testing:BOOL=ON\n")
        control = builds.build_fields(self.root)
        cache.write_text("Testing:BOOL=ON\nMVMC_CUDA:BOOL=OFF\n")
        self.assertEqual(builds.build_fields(self.root), control)
        with self.assertRaisesRegex(ValueError, "CUDA"):
            builds.build_fields(self.root, cuda=True)
        cache.write_text("Testing:BOOL=ON\nMVMC_CUDA:BOOL=ON\n")
        self.assertEqual(builds.build_fields(self.root, cuda=True), control)
        with self.assertRaisesRegex(ValueError, "CUDA"):
            builds.build_fields(self.root)

    def test_import_existing_control(self):
        args = self.args
        original = builds.prepare(args)
        self.retain(original)
        args.cache = self.root / "another"
        args.import_control = original.out
        args.out = self.root / "next"
        with self.assertRaisesRegex(ValueError, "Import requires"):
            builds.prepare(args)
        args.base_build = original.base
        daily = builds.prepare(args)
        self.assertEqual(daily.reuse_upstream, original.out)
        args.import_control = None
        args.out = self.root / "last"
        self.assertEqual(builds.prepare(args).reuse_upstream, original.out)

    def test_source_and_profile_checks(self):
        args = self.args
        source = args.candidate_source
        (source / ".git").mkdir()
        with patch.object(builds, "output", return_value=args.candidate_id), \
                patch.object(builds, "source_pin", return_value=read(args.candidate_pin)) as pin:
            builds.checked_source(source, None, args.candidate_id)
            pin.assert_called_once_with(source, args.candidate_id, source)
            with self.assertRaisesRegex(ValueError, "Checkout revision"):
                builds.checked_source(source, None, "b" * 40)
        with self.assertRaisesRegex(ValueError, "requires a source pin"):
            builds.checked_source(args.base_source, None, args.candidate_id)
        (args.base_source / "CMakeLists.txt").write_text("changed")
        with self.assertRaisesRegex(ValueError, "Build input differs"):
            builds.prepare(args)
        self.assertEqual(self.calls, [])
        for option in ("-DGIT_SUBMODULE_UPDATE=ON", "-DTesting=OFF", "-DSTDFACE_DIR=other",
                       "-DPFAFFIAN_BLOCKED=ON", "-DCMAKE_BUILD_TYPE=Debug", "-B"):
            with self.assertRaises(ValueError):
                builds.definitions([option])

    def test_cache_verifies_binaries_tools_and_compilers(self):
        args = self.args
        first = builds.prepare(args)
        args.out = self.root / "next"
        args.jobs = 2
        second = builds.prepare(args)
        self.assertEqual(first.base, second.base)
        self.assertEqual(first.candidate, second.candidate)
        self.assertEqual(self.calls, [True, False])
        (first.base / "src/mVMC/vmc.out").write_text("changed")
        third = builds.prepare(args)
        self.assertNotEqual(first.base, third.base)
        self.assertEqual(first.candidate, third.candidate)
        (first.candidate / "tool/mvmc_series").unlink()
        fourth = builds.prepare(args)
        self.assertNotEqual(first.candidate, fourth.candidate)
        self.assertEqual(third.base, fourth.base)
        self.tool.write_text("new compiler")
        builds.prepare(args)
        self.assertEqual(self.calls, [True, False, False, True, True, False])

    def imported(self, name):
        args = self.args
        args.base_build = self.root / name
        args.base_build.mkdir()
        self.configure(args.base_source, args.base_build, builds.definitions(args.cmake_arg), 1, False)
        self.calls.clear()
        return args.base_build

    def test_imported_reference(self):
        args = self.args
        args.cmake_arg = ["-DCONFIG=gcc", "-DBLAS_LIBRARIES=first;second"]
        directory = self.imported("existing")
        first = builds.prepare(args)
        self.assertEqual(first.base, directory)
        self.retain(first)
        args.out = self.root / "daily"
        daily = builds.prepare(args)
        self.assertEqual(daily.reuse_upstream, first.out)
        self.assertEqual(daily._selected, first._selected)
        args.fresh = True
        self.assertEqual(builds.prepare(args).base, directory)
        args.base_build = None
        self.assertEqual(builds.prepare(args).base, directory)
        self.assertEqual(self.calls, [True])
        args.base_build = directory
        (directory / "src/mVMC/vmcdry.out").write_text("changed")
        for fresh in (False, True):
            args.fresh = fresh
            with self.assertRaisesRegex(ValueError, "imported reference build changed"):
                builds.prepare(args)
        self.assertEqual(self.calls, [True])

    def test_invalid_reference_never_triggers_a_rebuild(self):
        args = self.args
        args.cmake_arg = ["-DCONFIG=gcc"]
        directory = self.imported("existing")
        cache = directory / "CMakeCache.txt"
        original = cache.read_text()
        for old, new in (("=gcc", "=another"), (str(directory), str(self.root)),
                         (str(args.base_source), str(args.candidate_source)),
                         ("GIT_SUBMODULE_UPDATE:STRING=OFF", "GIT_SUBMODULE_UPDATE:STRING=ON")):
            cache.write_text(original.replace(old, new))
            with self.assertRaises(ValueError):
                builds.prepare(args)
        cache.write_text(original)
        binary = directory / "src/mVMC/vmc.out"
        binary.unlink()
        binary.symlink_to(self.tool)
        with self.assertRaisesRegex(ValueError, "linked reference"):
            builds.prepare(args)
        self.assertEqual(self.calls, [])

    def test_import_must_match_stored_control(self):
        args = self.args
        first = builds.prepare(args)
        self.retain(first)
        directory = self.imported("different")
        (directory / "src/mVMC/vmc.out").write_text("other image")
        args.out = self.root / "daily"
        with self.assertRaisesRegex(ValueError, "Stored and requested reference"):
            builds.prepare(args)
        args.base_build, args.fresh = None, True
        self.assertEqual(builds.prepare(args).base, first.base)
        self.assertEqual(self.calls, [])

    def test_daily_fresh_and_resume(self):
        args = self.args
        initial = builds.prepare(args)
        self.retain(initial)
        args.out = self.root / "daily"
        args.candidate_option = ["pair"]
        daily = builds.prepare(args)
        self.assertIsNone(daily.base)
        self.assertIsNone(daily.base_pin)
        self.assertEqual(daily.reuse_upstream, initial.out)
        args.fresh, args.out = True, self.root / "fresh"
        fresh = builds.prepare(args)
        self.assertEqual(fresh.base, initial.base)
        self.retain(fresh)
        self.assertEqual(self.calls, [True, False])
        args.fresh, args.resume, args.out = False, True, daily.out
        self.assertEqual(builds.prepare(args).reuse_upstream, initial.out)
        args.out, args.candidate_option = initial.out, []
        self.assertIsNone(builds.prepare(args).reuse_upstream)
        args.candidate_option = ["spin"]
        with self.assertRaisesRegex(ValueError, "changed since interruption"):
            builds.prepare(args)

    def test_control_selection(self):
        args = self.args
        first = builds.prepare(args)
        self.retain(first)
        args.out = self.root / "next"
        pin = read(args.candidate_pin)
        pin["revision"] = args.candidate_id = "b" * 40
        save(args.candidate_pin, pin)
        self.assertEqual(builds.prepare(args).reuse_upstream, first.out)
        self.assertEqual(self.calls, [True, False, True])
        self.machine["cores"] = 8
        self.assertIsNone(builds.prepare(args).reuse_upstream)
        self.machine["cores"] = 4
        args.cmake_arg = ["-DCONFIG=gcc"]
        self.assertIsNone(builds.prepare(args).reuse_upstream)
        args.cmake_arg = []
        plan = read(first.out / "plan.json")
        save(first.out / "plan.json", dict(plan, tag="changed"))
        with self.assertRaisesRegex(ValueError, "Stored control"):
            builds.prepare(args)


if __name__ == "__main__":
    unittest.main()
