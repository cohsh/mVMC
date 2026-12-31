"""Student t probabilities shared by the statistical gates and diagnostics."""
import math


def student_t_cdf(t, dof):
    """Evaluate the finite trigonometric sum for a positive integer dof.

    The absolute error is near one unit in the last place. A tail far
    below that resolution is therefore reported as zero.
    """
    if isinstance(dof, bool) or not isinstance(dof, int) or dof < 1:
        raise ValueError("positive dof required")

    def integral_cos_power(theta, power):
        base = theta if power % 2 == 0 else math.sin(theta)
        start = 2 if power % 2 == 0 else 3
        for m in range(start, power + 1, 2):
            base = (math.sin(theta) * math.cos(theta) ** (m - 1) / m
                    + (m - 1) * base / m)
        return base

    theta = math.atan(abs(t) / math.sqrt(dof))
    ratio = (integral_cos_power(theta, dof - 1) /
             integral_cos_power(math.pi / 2, dof - 1))
    return 0.5 + math.copysign(0.5 * ratio, t)


def student_t_quantile(probability, dof):
    """Return the positive quantile that leaves an upper tail of probability."""
    if not 0.0 < probability < 0.5:
        raise ValueError("upper-tail probability between 0 and 1/2 required")
    target = 1.0 - probability
    lo, hi = 0.0, 1.0
    while student_t_cdf(hi, dof) < target:
        hi *= 2.0
    for unused in range(100):
        mid = (lo + hi) / 2.0
        if student_t_cdf(mid, dof) < target:
            lo = mid
        else:
            hi = mid
    return hi


def student_t_two_sided(t, dof):
    """Probability that the absolute value is at least as large as |t|."""
    if math.isinf(t):
        return 0.0
    return min(1.0, max(0.0, 2.0 * (1.0 - student_t_cdf(abs(t), dof))))
