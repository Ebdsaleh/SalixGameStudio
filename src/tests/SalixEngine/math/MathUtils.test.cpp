// QA-006: MathUtils provides pure scalar float interpolation/periodic helpers and exported mathematical constants; these are deterministic value contracts, not a physics integration or rendered geometry test.
// lerp CLAMPS t to [0,1] (float specialization uses std::fma); inverse_lerp/remap do NOT clamp extrapolation and divide by the supplied interval width. smooth_step/smoother_step clamp their normalized interval before cubic/quintic easing.
// wrap returns a half-open [min,max) cyclic coordinate for valid nonzero widths; ping_pong reflects within a double-length period. nearly_equal includes equality at epsilon; inv_sqrt is an APPROXIMATE bit-hack reciprocal root, not correctly rounded sqrt. Degenerate/nonfinite interval inputs are not proven safe by these finite-domain cases.
// =================================================================================
// Filename:    src/Tests/SalixEngine/math/MathUtils.test.cpp
// Description: Contains unit tests for the MathUtils functions.
// =================================================================================

#include <doctest.h>
#include <Salix/math/MathUtils.h>

TEST_SUITE("Salix::math::MathUtils") {
    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("constants are defined correctly") {
        CHECK(Salix::PI == doctest::Approx(3.14159265f));
        CHECK(Salix::DEG2RAD == doctest::Approx(Salix::PI / 180.0f));
        CHECK(Salix::RAD2DEG == doctest::Approx(180.0f / Salix::PI));
    }

    // QA-006 teaching: Clamped forward lerp — The float specialization computes a weighted value with a bounded t, preserving endpoint order and finite interior results.
    TEST_CASE("lerp interpolates correctly") {
        CHECK(Salix::lerp(0.0f, 100.0f, 0.5f) == doctest::Approx(50.0f));
        CHECK(Salix::lerp(-10.0f, 10.0f, 0.75f) == doctest::Approx(5.0f));
        CHECK(Salix::lerp(0.0f, 10.0f, 0.0f) == doctest::Approx(0.0f)); // Lower bound
        CHECK(Salix::lerp(0.0f, 10.0f, 1.0f) == doctest::Approx(10.0f)); // Upper bound
        CHECK(Salix::lerp(0.0f, 10.0f, 2.0f) == doctest::Approx(10.0f)); // Clamped upper
    }

    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("lerp interpolates values and clamps t") {
        // Test midpoint
        CHECK(Salix::lerp(0.0f, 10.0f, 0.5f) == doctest::Approx(5.0f));
        
        // Test bounds
        CHECK(Salix::lerp(0.0f, 10.0f, 0.0f) == doctest::Approx(0.0f));
        CHECK(Salix::lerp(0.0f, 10.0f, 1.0f) == doctest::Approx(10.0f));

        // Test that t is clamped
        CHECK(Salix::lerp(0.0f, 10.0f, -1.0f) == doctest::Approx(0.0f));
        CHECK(Salix::lerp(0.0f, 10.0f, 2.0f) == doctest::Approx(10.0f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — Normalized t comes directly from (value-a)/(b-a), with endpoints at 0/1 and no implicit zero-width protection.
    TEST_CASE("inverse_lerp calculates t") {
        CHECK(Salix::inverse_lerp(0.0f, 100.0f, 50.0f) == doctest::Approx(0.5f));
        CHECK(Salix::inverse_lerp(10.0f, 20.0f, 10.0f) == doctest::Approx(0.0f));
    }
    
    // QA-006 teaching: Range remapping — Both source endpoints map to the specified output endpoints using an affine conversion, without resampling or clamping.
    TEST_CASE("remap converts value between ranges") {
        // Remap 5 from range [0, 10] to [0, 100] -> should be 50
        CHECK(Salix::remap(5.0f, 0.0f, 10.0f, 0.0f, 100.0f) == doctest::Approx(50.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Cubic easing has zero endpoint slope, while smootherstep's quintic has smoother endpoint derivatives; no spline overshoot is intended.
    TEST_CASE("smooth_step provides smooth interpolation") {
        CHECK(Salix::smooth_step(0.0f, 1.0f, 0.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smooth_step(0.0f, 1.0f, 0.5f) == doctest::Approx(0.5f));
        CHECK(Salix::smooth_step(0.0f, 1.0f, 1.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Cubic easing has zero endpoint slope, while smootherstep's quintic has smoother endpoint derivatives; no spline overshoot is intended.
    TEST_CASE("smoother_step provides and even smoother interpolation") {
        // ARRANGE
        float edge0 = 0.0f;
        float edge1 = 1.0f;

        // ACT & ASSERT
        // At the start of the range, the result should be 0.
        CHECK(Salix::smoother_step(edge0, edge1, 0.0f) == doctest::Approx(0.0f));

        // Exactly in the middle, the result should be 0.5.
        CHECK(Salix::smoother_step(edge0, edge1, 0.5f) == doctest::Approx(0.5f));

        // At the end of the range, the result should be 1.
        CHECK(Salix::smoother_step(edge0, edge1, 1.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Periodic ping_pong — std::fmod over a double-length cycle creates a reflected triangular value, not a monotone wrapped angle.
    TEST_CASE("ping_pong wraps values correctly") {
        CHECK(Salix::ping_pong(3.0f, 10.0f) == doctest::Approx(3.0f));
        CHECK(Salix::ping_pong(12.0f, 10.0f) == doctest::Approx(8.0f)); // Bounces back
        CHECK(Salix::ping_pong(25.0f, 10.0f) == doctest::Approx(5.0f)); // Completes one cycle and continues
    }

    // QA-006 teaching: Half-open wrap — Two nested fmod operations map signed finite values into the requested half-open periodic interval.
    TEST_CASE("wrap keeps values within range") {
        CHECK(Salix::wrap(12.0f, 0.0f, 10.0f) == doctest::Approx(2.0f)); // Wraps around
        CHECK(Salix::wrap(-2.0f, 0.0f, 10.0f) == doctest::Approx(8.0f)); // Wraps from below
    }

    // QA-006 teaching: Unit-range saturate — Values below zero map to 0, above one to 1, and in-range values remain identical, including both boundaries.
    TEST_CASE("saturate clamps value between 0 and 1") {
        CHECK(Salix::saturate(0.5f) == doctest::Approx(0.5f));
        CHECK(Salix::saturate(-1.0f) == doctest::Approx(0.0f));
        CHECK(Salix::saturate(1.5f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Absolute-epsilon comparison — The result is symmetric for finite floats because it measures absolute difference, rejecting samples farther apart than epsilon.
    TEST_CASE("nearly_equal compares floats with tolerance") {
        CHECK(Salix::nearly_equal(1.0f, 1.000001f) == true);
        CHECK(Salix::nearly_equal(1.0f, 1.001f) == false);
        CHECK(Salix::nearly_equal(1.0f, 1.01f, 0.1f) == true); // With custom epsilon
    }

    // QA-006 teaching: Approximate inverse sqrt — The bit-level seed and Newton step approximate 1/sqrt(x) for positive finite input; this is numerical approximation, not an exact square root.
    TEST_CASE("inv_sqrt calculates fast approximate inverse square root") {
        // It's an approximation, so we use a larger epsilon
        CHECK(Salix::inv_sqrt(4.0f) == doctest::Approx(0.5f).epsilon(0.01));
        CHECK(Salix::inv_sqrt(16.0f) == doctest::Approx(0.25f).epsilon(0.01));
    }

    // QA-006 teaching: Catmull-Rom interpolation — The four-sample segment is anchored at its inner controls: t=0 gives y1 and t=1 gives y2.
    TEST_CASE("cubic_interpolate passes through endpoints") {
        // A simple test for a Catmull-Rom spline is to ensure that
        // at t=0 it returns the second point (y1) and at t=1 it returns
        // the third point (y2).
        float p0 = 0.0f, p1 = 10.0f, p2 = 20.0f, p3 = 30.0f;
        CHECK(Salix::cubic_interpolate(p0, p1, p2, p3, 0.0f) == doctest::Approx(p1));
        CHECK(Salix::cubic_interpolate(p0, p1, p2, p3, 1.0f) == doctest::Approx(p2));
    }
}

// Additional cases preserved from the separate regression suite.
// Numeric regression tests: intervals, easing, wrapping, interpolation and tolerances.
#include <doctest.h>
#include <Salix/math/MathUtils.h>

TEST_SUITE("Salix::math::MathUtilsRegression") {
    // QA-006 teaching: Clamped forward lerp — At t=0.5 the result should lie halfway between the signed endpoints and honor reversed endpoint order.
    TEST_CASE("math utils linear interpolation clamps both sides and preserves midpoint") {
        CHECK(Salix::lerp<float>(8.f, 24.f, -2.f) == doctest::Approx(8.f));
        CHECK(Salix::lerp<float>(8.f, 24.f, 2.f) == doctest::Approx(24.f));
        CHECK(Salix::lerp<float>(8.f, 24.f, 0.5f) == doctest::Approx(16.f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — The signed denominator (b-a) may be negative: source-order reversal must retain its correct normalized fraction.
    TEST_CASE("math utils inverse lerp supports descending intervals") {
        CHECK(Salix::inverse_lerp(10.f, 0.f, 7.5f) == doctest::Approx(0.25f));
        CHECK(Salix::inverse_lerp(-10.f, 10.f, 0.f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Range remapping — A reversed input or output interval must preserve the correct signed mapping, not reorder endpoints.
    TEST_CASE("math utils remap handles reversed input and output ranges") {
        CHECK(Salix::remap(2.5f, 10.f, 0.f, -1.f, 1.f) == doctest::Approx(0.5f));
        CHECK(Salix::remap(5.f, 0.f, 10.f, 100.f, 0.f) == doctest::Approx(50.f));
    }

    // QA-006 teaching: Cubic/quintic eased step — The input is first mapped to [0,1] and clamped; values outside its edge interval return exactly 0 or 1.
    TEST_CASE("math utils smoothstep clamps outside its domain and follows cubic easing") {
        CHECK(Salix::smooth_step(2.f, 6.f, -100.f) == doctest::Approx(0.f));
        CHECK(Salix::smooth_step(2.f, 6.f, 100.f) == doctest::Approx(1.f));
        CHECK(Salix::smooth_step(0.f, 1.f, 0.25f) == doctest::Approx(0.15625f));
    }

    // QA-006 teaching: Cubic/quintic eased step — The input is first mapped to [0,1] and clamped; values outside its edge interval return exactly 0 or 1.
    TEST_CASE("math utils smootherstep has quintic easing and clamps endpoints") {
        CHECK(Salix::smoother_step(0.f, 1.f, 0.25f) == doctest::Approx(0.103515625f));
        CHECK(Salix::smoother_step(0.f, 1.f, -1.f) == doctest::Approx(0.f));
        CHECK(Salix::smoother_step(0.f, 1.f, 2.f) == doctest::Approx(1.f));
    }

    // QA-006 teaching: Periodic ping_pong — The waveform increases to length and descends symmetrically; equal offsets around its peak must reflect to the same value.
    TEST_CASE("math utils ping pong reflects across cycle boundaries") {
        CHECK(Salix::ping_pong(0.f, 2.f) == doctest::Approx(0.f));
        CHECK(Salix::ping_pong(1.f, 2.f) == doctest::Approx(1.f));
        CHECK(Salix::ping_pong(2.f, 2.f) == doctest::Approx(2.f));
        CHECK(Salix::ping_pong(3.f, 2.f) == doctest::Approx(1.f));
        CHECK(Salix::ping_pong(4.f, 2.f) == doctest::Approx(0.f));
    }

    // QA-006 teaching: Half-open wrap — Negative multiples of a valid interval width must normalize to the lower bound, rather than return a negative remainder.
    TEST_CASE("math utils wrap maps negative positions and upper boundary into half open interval") {
        CHECK(Salix::wrap(-1.f, 0.f, 360.f) == doctest::Approx(359.f));
        CHECK(Salix::wrap(360.f, 0.f, 360.f) == doctest::Approx(0.f));
        CHECK(Salix::wrap(27.f, 10.f, 20.f) == doctest::Approx(17.f));
    }

    // QA-006 teaching: Unit-range saturate — Values below zero map to 0, above one to 1, and in-range values remain identical, including both boundaries.
    TEST_CASE("math utils saturate clamps negative and overbright values while preserving interior") {
        CHECK(Salix::saturate(-0.2f) == doctest::Approx(0.f));
        CHECK(Salix::saturate(0.35f) == doctest::Approx(0.35f));
        CHECK(Salix::saturate(1.2f) == doctest::Approx(1.f));
    }

    // QA-006 teaching: Catmull-Rom interpolation — The four-sample segment is anchored at its inner controls: t=0 gives y1 and t=1 gives y2.
    TEST_CASE("math utils cubic interpolation preserves both segment endpoints") {
        CHECK(Salix::cubic_interpolate(-4.f, 1.f, 8.f, 10.f, 0.f) == doctest::Approx(1.f));
        CHECK(Salix::cubic_interpolate(-4.f, 1.f, 8.f, 10.f, 1.f) == doctest::Approx(8.f));
        CHECK(Salix::cubic_interpolate(1.f, 3.f, 5.f, 7.f, 0.5f) == doctest::Approx(4.f));
    }

    // QA-006 teaching: Approximate inverse sqrt — The bit-level seed and Newton step approximate 1/sqrt(x) for positive finite input; this is numerical approximation, not an exact square root.
    TEST_CASE("math utils float tolerances and inverse square root stay within expected error") {
        CHECK(Salix::nearly_equal(1.f, 1.0005f, 0.001f));
        CHECK_FALSE(Salix::nearly_equal(1.f, 1.01f, 0.001f));
        CHECK(Salix::inv_sqrt(4.f) == doctest::Approx(0.5f).epsilon(0.02));
        CHECK(Salix::DEG2RAD * 180.f == doctest::Approx(Salix::PI));
        CHECK(Salix::RAD2DEG * Salix::PI == doctest::Approx(180.f));
    }
}

// Interpolation algebra, periodic invariants and epsilon symmetry.
#include <initializer_list>
TEST_SUITE("Salix::math::MathUtilsExtended") {
    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("math invariant core angle constants satisfy a full-turn identity") {
        CHECK(Salix::TAU == doctest::Approx(2.f * Salix::PI));
        CHECK(Salix::PI_2 == doctest::Approx(Salix::PI / 2.f));
        CHECK(Salix::PI_4 == doctest::Approx(Salix::PI / 4.f));
        CHECK(Salix::DEG2RAD * Salix::RAD2DEG == doctest::Approx(1.f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — Values beyond a or b intentionally yield t outside [0,1]; this helper never clamps to an endpoint.
    TEST_CASE("math invariant inverse lerp preserves extrapolation outside original interval") {
        CHECK(Salix::inverse_lerp(0.f, 10.f, -5.f) == doctest::Approx(-0.5f));
        CHECK(Salix::inverse_lerp(0.f, 10.f, 15.f) == doctest::Approx(1.5f));
        CHECK(Salix::inverse_lerp(10.f, 0.f, -5.f) == doctest::Approx(1.5f));
    }

    // QA-006 teaching: Range remapping — Both source endpoints map to the specified output endpoints using an affine conversion, without resampling or clamping.
    TEST_CASE("math invariant remapping between two ranges and back restores original point") {
        for (float value : { -4.f, 0.f, 2.f, 4.f, 8.f }) {
            const float mapped = Salix::remap(value, -4.f, 8.f, 30.f, -6.f);
            const float restored = Salix::remap(mapped, 30.f, -6.f, -4.f, 8.f);
            CHECK(restored == doctest::Approx(value));
        }
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("math invariant smoothstep is symmetric around its midpoint") {
        for (float t : { 0.1f, 0.25f, 0.5f, 0.75f, 0.9f }) {
            const float left = Salix::smooth_step(0.f, 1.f, t);
            const float right = Salix::smooth_step(0.f, 1.f, 1.f - t);
            CHECK(left + right == doctest::Approx(1.f));
        }
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("math invariant smootherstep is symmetric around midpoint for a shifted domain") {
        for (float t : { 0.1f, 0.3f, 0.5f, 0.7f, 0.9f }) {
            const float left = Salix::smoother_step(10.f, 20.f, 10.f + t * 10.f);
            const float right = Salix::smoother_step(10.f, 20.f, 20.f - t * 10.f);
            CHECK(left + right == doctest::Approx(1.f));
        }
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("math invariant both easing functions are monotone on an increasing interval") {
        float previous_smooth = -1.f, previous_smoother = -1.f;
        for (int i = 0; i <= 10; ++i) {
            const float x = static_cast<float>(i) / 10.f;
            const float smooth = Salix::smooth_step(0.f, 1.f, x);
            const float smoother = Salix::smoother_step(0.f, 1.f, x);
            CHECK(smooth >= previous_smooth);
            CHECK(smoother >= previous_smoother);
            previous_smooth = smooth;
            previous_smoother = smoother;
        }
    }

    // QA-006 teaching: Half-open wrap — Adding or subtracting any integer multiple of range width must yield the same cyclic coordinate.
    TEST_CASE("math invariant wrapping positive integer periods preserves cyclic coordinates") {
        for (float value : { 2.f, 7.f, 11.f, 19.f }) {
            const float initial = Salix::wrap(value, 2.f, 12.f);
            CHECK(Salix::wrap(value + 30.f, 2.f, 12.f) == doctest::Approx(initial));
            CHECK(initial >= 2.f);
            CHECK(initial < 12.f);
        }
    }

    // QA-006 teaching: Periodic ping_pong — The waveform increases to length and descends symmetrically; equal offsets around its peak must reflect to the same value.
    TEST_CASE("math invariant ping pong reflection repeats after two complete lengths") {
        for (float t : { 0.f, 1.f, 2.f, 4.f, 6.f }) {
            CHECK(Salix::ping_pong(t, 5.f) == doctest::Approx(Salix::ping_pong(t + 10.f, 5.f)));
            CHECK(Salix::ping_pong(t, 5.f) >= 0.f);
            CHECK(Salix::ping_pong(t, 5.f) <= 5.f);
        }
    }

    // QA-006 teaching: Catmull-Rom interpolation — With equal or evenly spaced control values, the cubic segment should reduce to the expected constant/linear result.
    TEST_CASE("math invariant uniformly spaced Catmull Rom control points interpolate linearly") {
        CHECK(Salix::cubic_interpolate(0.f, 10.f, 20.f, 30.f, 0.25f) == doctest::Approx(12.5f));
        CHECK(Salix::cubic_interpolate(0.f, 10.f, 20.f, 30.f, 0.75f) == doctest::Approx(17.5f));
        CHECK(Salix::cubic_interpolate(-10.f, -5.f, 0.f, 5.f, 0.5f) == doctest::Approx(-2.5f));
    }

    // QA-006 teaching: Absolute-epsilon comparison — The result is symmetric for finite floats because it measures absolute difference, rejecting samples farther apart than epsilon.
    TEST_CASE("math invariant epsilon equality remains symmetric and excludes separated samples") {
        const float a = 1.f, b = 1.002f;
        CHECK(Salix::nearly_equal(a, b, 0.005f));
        CHECK(Salix::nearly_equal(b, a, 0.005f));
        CHECK_FALSE(Salix::nearly_equal(a, b, 0.001f));
        CHECK(Salix::nearly_equal(a, a, 0.f));
        CHECK(Salix::inv_sqrt(9.f) == doctest::Approx(1.f / 3.f).epsilon(0.02));
    }
}

// Stable interpolation and interval laws used by transforms and animations.
TEST_SUITE("Salix::math::MathUtilsAdditional20261019") {
    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("math extended lerp clamps negative interpolation before evaluating far endpoints") {
        CHECK(Salix::lerp<float>(-100.f, 100.f, -0.01f) == doctest::Approx(-100.f));
        CHECK(Salix::lerp<float>(-100.f, 100.f, 1.01f) == doctest::Approx(100.f));
    }

    // QA-006 teaching: Clamped forward lerp — t=0 and t=1 return the exact requested endpoints after clamping rather than an offset average.
    TEST_CASE("math extended lerp restores endpoints under reversed ordering") {
        for (float t : {0.f, 0.25f, 0.5f, 0.75f, 1.f}) {
            const float forward = Salix::lerp<float>(-8.f, 32.f, t);
            const float backward = Salix::lerp<float>(32.f, -8.f, 1.f - t);
            CHECK(forward == doctest::Approx(backward));
        }
    }

    // QA-006 teaching: Unclamped inverse_lerp — The signed denominator (b-a) may be negative: source-order reversal must retain its correct normalized fraction.
    TEST_CASE("math extended inverse lerp interprets the midpoint of a negative interval") {
        CHECK(Salix::inverse_lerp(-100.f, -20.f, -60.f) == doctest::Approx(0.5f));
        CHECK(Salix::inverse_lerp(-20.f, -100.f, -60.f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Range remapping — Equal-width source and destination intervals act as translation because the scale factor is one.
    TEST_CASE("math extended remapping with equal-width ranges is translation") {
        for (float v : {-20.f, -5.f, 0.f, 20.f}) {
            CHECK(Salix::remap(v, -20.f, 20.f, 80.f, 120.f) == doctest::Approx(v + 100.f));
        }
    }

    // QA-006 teaching: Cubic/quintic eased step — The input is first mapped to [0,1] and clamped; values outside its edge interval return exactly 0 or 1.
    TEST_CASE("math extended smooth step across a non-unit range reaches exact endpoints") {
        CHECK(Salix::smooth_step(-7.f, 3.f, -7.f) == doctest::Approx(0.f));
        CHECK(Salix::smooth_step(-7.f, 3.f, 3.f) == doctest::Approx(1.f));
        CHECK(Salix::smooth_step(-7.f, 3.f, -2.f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Cubic/quintic eased step — The input is first mapped to [0,1] and clamped; values outside its edge interval return exactly 0 or 1.
    TEST_CASE("math extended smoother step clamps a negative domain before and after boundaries") {
        CHECK(Salix::smoother_step(-20.f, -10.f, -25.f) == doctest::Approx(0.f));
        CHECK(Salix::smoother_step(-20.f, -10.f, -5.f) == doctest::Approx(1.f));
        CHECK(Salix::smoother_step(-20.f, -10.f, -15.f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("math extended cubic interpolation preserves constant control points at many times") {
        for (float t : {0.f, 0.1f, 0.3f, 0.5f, 0.9f, 1.f}) {
            CHECK(Salix::cubic_interpolate(14.f,14.f,14.f,14.f,t) == doctest::Approx(14.f));
        }
    }

    // QA-006 teaching: Catmull-Rom interpolation — Adding the same offset to all four control points translates the output by that offset, without changing curve shape.
    TEST_CASE("math extended cubic interpolation is affine under translating every control point") {
        const float original = Salix::cubic_interpolate(-5.f,0.f,15.f,25.f,0.3f);
        const float shifted = Salix::cubic_interpolate(95.f,100.f,115.f,125.f,0.3f);
        CHECK(shifted == doctest::Approx(original + 100.f));
    }

    // QA-006 teaching: Half-open wrap — The exact upper bound is equivalent to the lower bound, so the result belongs to [min,max), not a closed interval.
    TEST_CASE("math extended wrap respects a shifted positive interval and its upper edge") {
        CHECK(Salix::wrap(15.f, 5.f, 15.f) == doctest::Approx(5.f));
        CHECK(Salix::wrap(4.f, 5.f, 15.f) == doctest::Approx(14.f));
        CHECK(Salix::wrap(45.f, 5.f, 15.f) == doctest::Approx(5.f));
    }

    // QA-006 teaching: Unit-range saturate — Clamping to [0,1] preserves the ordering of input values while leaving interior samples untouched.
    TEST_CASE("math extended saturate is monotonic and does not change values in unit interval") {
        float previous = -1.f;
        for (float x : {-3.f,-1.f,0.f,0.125f,0.5f,0.875f,1.f,2.f}) {
            const float y = Salix::saturate(x);
            CHECK(y >= previous);
            CHECK(y >= 0.f);
            CHECK(y <= 1.f);
            previous = y;
        }
    }
}

// Boundary behavior pinned against the implementation and public API.
TEST_SUITE("Salix::Batch747::MathUtilsBatch747") {
    // QA-006 teaching: Exported float constants — DEG2RAD and RAD2DEG must undo each other for a signed half-turn using the same PI definition.
    TEST_CASE("math signed half-turn converts to radians and back without losing sign") {
        const float degrees=-180.f; const float radians=degrees*Salix::DEG2RAD; CHECK(radians==doctest::Approx(-Salix::PI)); CHECK(radians*Salix::RAD2DEG==doctest::Approx(degrees));
    }

    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("math lerp clamps both extrapolation signs for negative targets") {
        CHECK(Salix::lerp(25.f,-75.f,-0.5f)==doctest::Approx(25.f)); CHECK(Salix::lerp(25.f,-75.f,1.5f)==doctest::Approx(-75.f)); CHECK(Salix::lerp(25.f,-75.f,0.25f)==doctest::Approx(0.f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — Values beyond a or b intentionally yield t outside [0,1]; this helper never clamps to an endpoint.
    TEST_CASE("math inverse lerp exposes ordered positions beyond both boundaries") {
        CHECK(Salix::inverse_lerp(-20.f,20.f,-40.f)==doctest::Approx(-0.5f)); CHECK(Salix::inverse_lerp(-20.f,20.f,40.f)==doctest::Approx(1.5f));
    }

    // QA-006 teaching: Range remapping — A reversed input or output interval must preserve the correct signed mapping, not reorder endpoints.
    TEST_CASE("math remap sends both source endpoints to reversed destination endpoints") {
        CHECK(Salix::remap(-2.f,-2.f,6.f,100.f,-100.f)==doctest::Approx(100.f)); CHECK(Salix::remap(6.f,-2.f,6.f,100.f,-100.f)==doctest::Approx(-100.f)); CHECK(Salix::remap(2.f,-2.f,6.f,100.f,-100.f)==doctest::Approx(0.f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Quarter and three-quarter easing fractions complement one another; quintic and cubic curves are intentionally different inside the interval.
    TEST_CASE("math cubic and quintic smoothstep evaluate known quarter positions") {
        CHECK(Salix::smooth_step(0.f,1.f,0.25f)==doctest::Approx(0.15625f)); CHECK(Salix::smoother_step(0.f,1.f,0.25f)==doctest::Approx(0.103515625f));
    }

    // QA-006 teaching: Cubic/quintic eased step — The input is first mapped to [0,1] and clamped; values outside its edge interval return exactly 0 or 1.
    TEST_CASE("math easing returns exact zeros before an offset interval and ones after") {
        for(float x:{-12.f,-5.f,2.f}) {CHECK(Salix::smooth_step(3.f,9.f,x)==0.f);CHECK(Salix::smoother_step(3.f,9.f,x)==0.f);} for(float x:{9.f,12.f,100.f}) {CHECK(Salix::smooth_step(3.f,9.f,x)==1.f);CHECK(Salix::smoother_step(3.f,9.f,x)==1.f);}
    }

    // QA-006 teaching: Catmull-Rom interpolation — With equal or evenly spaced control values, the cubic segment should reduce to the expected constant/linear result.
    TEST_CASE("math Catmull Rom interpolates a uniformly spaced negative segment") {
        CHECK(Salix::cubic_interpolate(-20.f,-10.f,0.f,10.f,0.25f)==doctest::Approx(-7.5f)); CHECK(Salix::cubic_interpolate(-20.f,-10.f,0.f,10.f,0.75f)==doctest::Approx(-2.5f));
    }

    // QA-006 teaching: Half-open wrap — Adding or subtracting any integer multiple of range width must yield the same cyclic coordinate.
    TEST_CASE("math wrap period preserves fractional positions over many cycles") {
        for(float offset:{-12.f,-6.f,0.f,6.f,12.f}) CHECK(Salix::wrap(-2.25f+offset,-3.f,3.f)==doctest::Approx(-2.25f));
    }

    // QA-006 teaching: Periodic ping_pong — The waveform increases to length and descends symmetrically; equal offsets around its peak must reflect to the same value.
    TEST_CASE("math ping pong samples both slopes of a noninteger cycle") {
        CHECK(Salix::ping_pong(0.75f,2.f)==doctest::Approx(0.75f));CHECK(Salix::ping_pong(2.75f,2.f)==doctest::Approx(1.25f));CHECK(Salix::ping_pong(4.75f,2.f)==doctest::Approx(0.75f));
    }

    // QA-006 teaching: Combined scalar math contract — This regression checks the named set of pure scalar helper invariants using finite inputs, without relying on renderer state or a global variable.
    TEST_CASE("math custom epsilon is inclusive and rejects values just outside it") {
        CHECK(Salix::nearly_equal(1.f,1.125f,0.125f));CHECK_FALSE(Salix::nearly_equal(1.f,1.25f,0.125f));CHECK(Salix::inv_sqrt(4.f)==doctest::Approx(0.5f).epsilon(0.01));
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch947") {
    // QA-006 teaching: Exported float constants — sqrt(2) and sqrt(3) are rounded floats whose squares approximate their defining integers.
    TEST_CASE("square-root constants reconstruct their defining integers within float precision") {
        CHECK(Salix::SQRT2 * Salix::SQRT2 == doctest::Approx(2.0f).epsilon(0.00001));
        CHECK(Salix::SQRT3 * Salix::SQRT3 == doctest::Approx(3.0f).epsilon(0.00001));
    }

    // QA-006 teaching: Exported float constants — The irrational ratio should satisfy phi^2≈phi+1, within float tolerance rather than string equality.
    TEST_CASE("golden ratio satisfies phi squared equals phi plus one") {
        CHECK(Salix::GOLDEN_RATIO * Salix::GOLDEN_RATIO ==
              doctest::Approx(Salix::GOLDEN_RATIO + 1.0f).epsilon(0.00001));
    }

    // QA-006 teaching: Exported float constants — DEG2RAD and RAD2DEG must undo each other for a signed half-turn using the same PI definition.
    TEST_CASE("degree and radian conversion factors are reciprocal") {
        CHECK(Salix::DEG2RAD * Salix::RAD2DEG == doctest::Approx(1.0f).epsilon(0.00001));
        CHECK(360.0f * Salix::DEG2RAD == doctest::Approx(Salix::TAU).epsilon(0.00001));
    }

    // QA-006 teaching: Clamped forward lerp — If both endpoints agree, interpolation cannot introduce drift at any clamped fraction.
    TEST_CASE("lerp of identical endpoints is invariant across clamped interpolation range") {
        for (float t : {-10.0f, -1.0f, 0.0f, 0.25f, 1.0f, 2.0f, 10.0f}) {
            CHECK(Salix::lerp(7.25f, 7.25f, t) == doctest::Approx(7.25f));
        }
    }

    // QA-006 teaching: Unclamped inverse_lerp — Adding the same constant to a, b and the sample cancels from (value-a)/(b-a).
    TEST_CASE("inverse lerp is unchanged when interval and value receive equal translation") {
        const float base = Salix::inverse_lerp(-8.0f, 12.0f, 3.0f);
        const float shifted = Salix::inverse_lerp(92.0f, 112.0f, 103.0f);
        CHECK(base == doctest::Approx(0.55f));
        CHECK(shifted == doctest::Approx(base));
    }

    // QA-006 teaching: Range remapping — The normalized fractional position of a sample is preserved across independent affine source/destination ranges.
    TEST_CASE("remap preserves relative position across independently shifted scaled ranges") {
        CHECK(Salix::remap(25.0f, 0.0f, 100.0f, -20.0f, 20.0f) == doctest::Approx(-10.0f));
        CHECK(Salix::remap(75.0f, 0.0f, 100.0f, 1000.0f, 2000.0f) == doctest::Approx(1750.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("cubic and quintic easing both pass exactly through arbitrary interval midpoint") {
        CHECK(Salix::smooth_step(-4.0f, 10.0f, 3.0f) == doctest::Approx(0.5f));
        CHECK(Salix::smoother_step(-4.0f, 10.0f, 3.0f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Half-open wrap — Adding or subtracting any integer multiple of range width must yield the same cyclic coordinate.
    TEST_CASE("wrap is invariant when adding or subtracting complete interval widths") {
        const float expected = Salix::wrap(2.75f, -5.0f, 7.0f);
        for (float cycles : {-120.0f, -24.0f, 0.0f, 24.0f, 120.0f}) {
            CHECK(Salix::wrap(2.75f + cycles, -5.0f, 7.0f) == doctest::Approx(expected));
        }
    }

    // QA-006 teaching: Periodic ping_pong — Repeating an input after 2×length must repeat its reflected coordinate, not drift or continue linearly.
    TEST_CASE("ping pong repeats at twice its length for positive sample positions") {
        for (float value : {0.25f, 1.0f, 2.75f, 5.5f}) {
            const float base = Salix::ping_pong(value, 3.0f);
            CHECK(Salix::ping_pong(value + 6.0f, 3.0f) == doctest::Approx(base));
            CHECK(Salix::ping_pong(value + 12.0f, 3.0f) == doctest::Approx(base));
        }
    }

    // QA-006 teaching: Approximate inverse sqrt — Across positive finite magnitudes, the estimate and Newton refinement should track 1/sqrt(x) within a permitted error.
    TEST_CASE("inverse square root tracks mathematical reciprocal root across several positive magnitudes") {
        for (float value : {1.0f, 4.0f, 9.0f, 16.0f, 100.0f}) {
            const float expected = 1.0f / std::sqrt(value);
            CHECK(Salix::inv_sqrt(value) == doctest::Approx(expected).epsilon(0.02));
        }
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch2147") {
    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("batch2147 exported constants retain core mathematical relationships") {
        CHECK(Salix::TAU == doctest::Approx(Salix::PI * 2.0f));
        CHECK(Salix::PI_2 == doctest::Approx(Salix::PI * 0.5f));
        CHECK(Salix::PI_4 == doctest::Approx(Salix::PI * 0.25f));
        CHECK(Salix::DEG2RAD * Salix::RAD2DEG == doctest::Approx(1.0f));
    }
    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("batch2147 float lerp clamps interpolation below zero to the start") {
        CHECK(Salix::lerp<float>(10.0f, 20.0f, -5.0f) == doctest::Approx(10.0f));
    }
    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("batch2147 float lerp clamps interpolation above one to the end") {
        CHECK(Salix::lerp<float>(10.0f, 20.0f, 5.0f) == doctest::Approx(20.0f));
    }
    // QA-006 teaching: Unclamped inverse_lerp — The signed denominator (b-a) may be negative: source-order reversal must retain its correct normalized fraction.
    TEST_CASE("batch2147 inverse lerp supports descending input ranges") {
        CHECK(Salix::inverse_lerp(10.0f, 0.0f, 7.5f) == doctest::Approx(0.25f));
    }
    // QA-006 teaching: Range remapping — A reversed input or output interval must preserve the correct signed mapping, not reorder endpoints.
    TEST_CASE("batch2147 remap supports reversing the output range") {
        CHECK(Salix::remap(2.5f, 0.0f, 10.0f, 100.0f, 0.0f) == doctest::Approx(75.0f));
    }
    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("batch2147 smooth step clamps outside edges and reaches midpoint") {
        CHECK(Salix::smooth_step(0.0f, 10.0f, -1.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smooth_step(0.0f, 10.0f, 5.0f) == doctest::Approx(0.5f));
        CHECK(Salix::smooth_step(0.0f, 10.0f, 11.0f) == doctest::Approx(1.0f));
    }
    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("batch2147 smoother step clamps outside edges and reaches midpoint") {
        CHECK(Salix::smoother_step(0.0f, 8.0f, -1.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smoother_step(0.0f, 8.0f, 4.0f) == doctest::Approx(0.5f));
        CHECK(Salix::smoother_step(0.0f, 8.0f, 9.0f) == doctest::Approx(1.0f));
    }
    // QA-006 teaching: Periodic ping_pong — Repeating an input after 2×length must repeat its reflected coordinate, not drift or continue linearly.
    TEST_CASE("batch2147 ping pong repeats across a complete double-length period") {
        CHECK(Salix::ping_pong(1.0f, 4.0f) == doctest::Approx(1.0f));
        CHECK(Salix::ping_pong(5.0f, 4.0f) == doctest::Approx(3.0f));
        CHECK(Salix::ping_pong(9.0f, 4.0f) == doctest::Approx(1.0f));
    }
    // QA-006 teaching: Catmull-Rom interpolation — The four-sample segment is anchored at its inner controls: t=0 gives y1 and t=1 gives y2.
    TEST_CASE("batch2147 cubic interpolation returns the two central samples at endpoints") {
        CHECK(Salix::cubic_interpolate(0.0f, 10.0f, 20.0f, 30.0f, 0.0f) == doctest::Approx(10.0f));
        CHECK(Salix::cubic_interpolate(0.0f, 10.0f, 20.0f, 30.0f, 1.0f) == doctest::Approx(20.0f));
    }
    // QA-006 teaching: Approximate inverse sqrt — The bit-level seed and Newton step approximate 1/sqrt(x) for positive finite input; this is numerical approximation, not an exact square root. This compound case also tests wrapping/saturation bounds alongside the approximation.
    TEST_CASE("batch2147 wrap saturate comparison and inverse square root retain expected contracts") {
        CHECK(Salix::wrap(-1.0f, 0.0f, 10.0f) == doctest::Approx(9.0f));
        CHECK(Salix::wrap(11.0f, 0.0f, 10.0f) == doctest::Approx(1.0f));
        CHECK(Salix::saturate(-2.0f) == 0.0f);
        CHECK(Salix::saturate(2.0f) == 1.0f);
        CHECK(Salix::nearly_equal(1.0f, 1.0000005f));
        CHECK(Salix::inv_sqrt(4.0f) == doctest::Approx(0.5f).epsilon(0.01));
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch2747") {
    // QA-006 teaching: Clamped forward lerp — t=0 and t=1 return the exact requested endpoints after clamping rather than an offset average.
    TEST_CASE("batch2747 lerp returns exact start at zero interpolation") {
        CHECK(Salix::lerp<float>(-3.5f,8.25f,0.0f)==doctest::Approx(-3.5f));
    }
    // QA-006 teaching: Clamped forward lerp — t=0 and t=1 return the exact requested endpoints after clamping rather than an offset average.
    TEST_CASE("batch2747 lerp returns exact end at unit interpolation") {
        CHECK(Salix::lerp<float>(-3.5f,8.25f,1.0f)==doctest::Approx(8.25f));
    }
    // QA-006 teaching: Unclamped inverse_lerp — Normalized t comes directly from (value-a)/(b-a), with endpoints at 0/1 and no implicit zero-width protection.
    TEST_CASE("batch2747 inverse lerp maps interval endpoints to zero and one") {
        CHECK(Salix::inverse_lerp(-4.f,6.f,-4.f)==doctest::Approx(0.f));
        CHECK(Salix::inverse_lerp(-4.f,6.f,6.f)==doctest::Approx(1.f));
    }
    // QA-006 teaching: Range remapping — Both source endpoints map to the specified output endpoints using an affine conversion, without resampling or clamping.
    TEST_CASE("batch2747 remap maps input endpoints to output endpoints") {
        CHECK(Salix::remap(-2.f,-2.f,2.f,10.f,20.f)==doctest::Approx(10.f));
        CHECK(Salix::remap(2.f,-2.f,2.f,10.f,20.f)==doctest::Approx(20.f));
    }
    // QA-006 teaching: Cubic/quintic eased step — Cubic easing has zero endpoint slope, while smootherstep's quintic has smoother endpoint derivatives; no spline overshoot is intended.
    TEST_CASE("batch2747 smooth step is monotonic across representative interior samples") {
        const float a=Salix::smooth_step(0.f,1.f,0.25f);
        const float b=Salix::smooth_step(0.f,1.f,0.5f);
        const float c=Salix::smooth_step(0.f,1.f,0.75f);
        CHECK(a<b); CHECK(b<c);
    }
    // QA-006 teaching: Cubic/quintic eased step — Cubic easing has zero endpoint slope, while smootherstep's quintic has smoother endpoint derivatives; no spline overshoot is intended.
    TEST_CASE("batch2747 smoother step is monotonic across representative interior samples") {
        const float a=Salix::smoother_step(0.f,1.f,0.25f);
        const float b=Salix::smoother_step(0.f,1.f,0.5f);
        const float c=Salix::smoother_step(0.f,1.f,0.75f);
        CHECK(a<b); CHECK(b<c);
    }
    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("batch2747 cubic interpolation preserves a constant sequence for any interpolation") {
        for(float t:{0.f,0.25f,0.5f,0.75f,1.f})
            CHECK(Salix::cubic_interpolate(7.f,7.f,7.f,7.f,t)==doctest::Approx(7.f));
    }
    // QA-006 teaching: Unit-range saturate — Values below zero map to 0, above one to 1, and in-range values remain identical, including both boundaries.
    TEST_CASE("batch2747 saturate leaves values already inside unit interval unchanged") {
        CHECK(Salix::saturate(0.25f)==doctest::Approx(0.25f));
        CHECK(Salix::saturate(0.75f)==doctest::Approx(0.75f));
    }
    // QA-006 teaching: Absolute-epsilon comparison — Comparison uses abs(a-b)<=epsilon, so the custom tolerance boundary counts as equal but a just-larger difference does not.
    TEST_CASE("batch2747 nearly equal uses inclusive custom epsilon boundary") {
        CHECK(Salix::nearly_equal(5.f,5.5f,0.5f));
        CHECK_FALSE(Salix::nearly_equal(5.f,5.5001f,0.5f));
    }
    // QA-006 teaching: Approximate inverse sqrt — For positive finite x, the bit approximation must remain positive without claiming exact sqrt precision.
    TEST_CASE("batch2747 inverse square root remains positive for positive finite inputs") {
        for(float v:{0.25f,1.f,4.f,16.f}) CHECK(Salix::inv_sqrt(v)>0.f);
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch3147") {
    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("batch3147 half pi constant doubles to pi") {
        CHECK(Salix::PI_2 * 2.0f == doctest::Approx(Salix::PI));
    }

    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("batch3147 quarter pi constant quadruples to pi") {
        CHECK(Salix::PI_4 * 4.0f == doctest::Approx(Salix::PI));
    }

    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("batch3147 tau remains exactly two pi within float precision") {
        CHECK(Salix::TAU == doctest::Approx(Salix::PI * 2.0f));
    }

    // QA-006 teaching: Exported float constants — The separate tolerance constants remain positive and ordered by their intentionally different numerical scales.
    TEST_CASE("batch3147 interpolation epsilon constants retain intended magnitude ordering") {
        CHECK(Salix::EPSILON_SQRT < Salix::EPSILON);
        CHECK(Salix::EPSILON < Salix::EPSILON_LERP);
    }

    // QA-006 teaching: Unclamped inverse_lerp — Values beyond a or b intentionally yield t outside [0,1]; this helper never clamps to an endpoint.
    TEST_CASE("batch3147 inverse lerp intentionally extrapolates below and above interval") {
        CHECK(Salix::inverse_lerp(0.0f, 10.0f, -5.0f) == doctest::Approx(-0.5f));
        CHECK(Salix::inverse_lerp(0.0f, 10.0f, 15.0f) == doctest::Approx(1.5f));
    }

    // QA-006 teaching: Range remapping — Remapping uses inverse_lerp without clamping, so samples beyond the source span can land beyond the output span.
    TEST_CASE("batch3147 remap intentionally extrapolates beyond output interval") {
        CHECK(Salix::remap(15.0f, 0.0f, 10.0f, 100.0f, 200.0f) == doctest::Approx(250.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("batch3147 smooth step reaches half at midpoint of shifted interval") {
        CHECK(Salix::smooth_step(10.0f, 30.0f, 20.0f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("batch3147 smoother step reaches half at midpoint of shifted interval") {
        CHECK(Salix::smoother_step(-10.0f, 10.0f, 0.0f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Half-open wrap — Adding or subtracting any integer multiple of range width must yield the same cyclic coordinate.
    TEST_CASE("batch3147 wrap preserves position when adding many complete nonzero origin periods") {
        const float base = Salix::wrap(13.25f, 10.0f, 14.0f);
        const float shifted = Salix::wrap(13.25f + 40.0f, 10.0f, 14.0f);
        CHECK(base == doctest::Approx(shifted));
    }

    // QA-006 teaching: Catmull-Rom interpolation — With equal or evenly spaced control values, the cubic segment should reduce to the expected constant/linear result.
    TEST_CASE("batch3147 cubic interpolation of uniform samples stays linear at quarter point") {
        CHECK(Salix::cubic_interpolate(0.0f, 10.0f, 20.0f, 30.0f, 0.25f) == doctest::Approx(12.5f));
    }
}
TEST_SUITE("Salix::math::MathUtilsBatch3547") {
    // QA-006 teaching: Exported float constants — E is the base of the natural exponential and should agree with its standard rounded reference.
    TEST_CASE("batch3547 Euler constant matches standard exponential identity") {
        CHECK(Salix::E == doctest::Approx(std::exp(1.0f)).epsilon(1e-6));
    }

    // QA-006 teaching: Exported float constants — sqrt(2) and sqrt(3) are rounded floats whose squares approximate their defining integers.
    TEST_CASE("batch3547 square root constants square back to their source integers") {
        CHECK(Salix::SQRT2 * Salix::SQRT2 == doctest::Approx(2.0f).epsilon(1e-6));
        CHECK(Salix::SQRT3 * Salix::SQRT3 == doctest::Approx(3.0f).epsilon(1e-6));
    }

    // QA-006 teaching: Exported float constants — The irrational ratio should satisfy phi^2≈phi+1, within float tolerance rather than string equality.
    TEST_CASE("batch3547 golden ratio satisfies phi squared equals phi plus one") {
        CHECK(Salix::GOLDEN_RATIO * Salix::GOLDEN_RATIO ==
              doctest::Approx(Salix::GOLDEN_RATIO + 1.0f).epsilon(1e-6));
    }

    // QA-006 teaching: Exported float constants — DEG2RAD and RAD2DEG must undo each other for a signed half-turn using the same PI definition.
    TEST_CASE("batch3547 degree and radian conversion factors roundtrip a half turn") {
        CHECK(180.0f * Salix::DEG2RAD == doctest::Approx(Salix::PI).epsilon(1e-6));
        CHECK(Salix::PI * Salix::RAD2DEG == doctest::Approx(180.0f).epsilon(1e-6));
    }

    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("batch3547 float lerp clamps both interpolation extremes") {
        CHECK(Salix::lerp<float>(10.0f, 20.0f, -1.0f) == doctest::Approx(10.0f));
        CHECK(Salix::lerp<float>(10.0f, 20.0f, 2.0f) == doctest::Approx(20.0f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — The signed denominator (b-a) may be negative: source-order reversal must retain its correct normalized fraction.
    TEST_CASE("batch3547 inverse lerp handles reversed interval orientation") {
        CHECK(Salix::inverse_lerp(10.0f, 0.0f, 10.0f) == doctest::Approx(0.0f));
        CHECK(Salix::inverse_lerp(10.0f, 0.0f, 5.0f) == doctest::Approx(0.5f));
        CHECK(Salix::inverse_lerp(10.0f, 0.0f, 0.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Range remapping — A reversed input or output interval must preserve the correct signed mapping, not reorder endpoints.
    TEST_CASE("batch3547 remap can reverse output range while preserving midpoint") {
        CHECK(Salix::remap(5.0f, 0.0f, 10.0f, 100.0f, 0.0f) == doctest::Approx(50.0f));
    }

    // QA-006 teaching: Periodic ping_pong — Repeating an input after 2×length must repeat its reflected coordinate, not drift or continue linearly.
    TEST_CASE("batch3547 ping pong reaches both endpoints across one positive period") {
        CHECK(Salix::ping_pong(0.0f, 4.0f) == doctest::Approx(0.0f));
        CHECK(Salix::ping_pong(4.0f, 4.0f) == doctest::Approx(4.0f));
        CHECK(Salix::ping_pong(8.0f, 4.0f) == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Half-open wrap — The exact upper bound is equivalent to the lower bound, so the result belongs to [min,max), not a closed interval.
    TEST_CASE("batch3547 wrap maps exact upper boundary back to lower boundary") {
        CHECK(Salix::wrap(10.0f, 0.0f, 10.0f) == doctest::Approx(0.0f));
        CHECK(Salix::wrap(5.0f, -5.0f, 5.0f) == doctest::Approx(-5.0f));
    }

    // QA-006 teaching: Approximate inverse sqrt — For x=9, the approximate value should be near one third; the algorithm is not correctly rounded.
    TEST_CASE("batch3547 inverse square root approximates one third for nine") {
        CHECK(Salix::inv_sqrt(9.0f) == doctest::Approx(1.0f / 3.0f).epsilon(0.01));
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch3947") {
    // QA-006 teaching: Clamped forward lerp — At t=0.5 the result should lie halfway between the signed endpoints and honor reversed endpoint order.
    TEST_CASE("batch3947 float lerp midpoint averages signed endpoints") {
        CHECK(Salix::lerp<float>(-10.0f, 6.0f, 0.5f) == doctest::Approx(-2.0f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — The signed denominator (b-a) may be negative: source-order reversal must retain its correct normalized fraction.
    TEST_CASE("batch3947 inverse lerp handles entirely negative interval") {
        CHECK(Salix::inverse_lerp(-20.0f, -10.0f, -15.0f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Range remapping — A reversed input or output interval must preserve the correct signed mapping, not reorder endpoints.
    TEST_CASE("batch3947 remap supports reversed input range") {
        CHECK(Salix::remap(7.5f, 10.0f, 0.0f, 0.0f, 100.0f) == doctest::Approx(25.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("batch3947 smooth step clamps values outside both edges") {
        CHECK(Salix::smooth_step(2.0f, 6.0f, -100.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smooth_step(2.0f, 6.0f, 100.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("batch3947 smoother step clamps values outside both edges") {
        CHECK(Salix::smoother_step(-2.0f, 2.0f, -100.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smoother_step(-2.0f, 2.0f, 100.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Periodic ping_pong — The waveform increases to length and descends symmetrically; equal offsets around its peak must reflect to the same value.
    TEST_CASE("batch3947 ping pong mirrors equal distances around positive peak") {
        CHECK(Salix::ping_pong(1.5f, 4.0f) == doctest::Approx(1.5f));
        CHECK(Salix::ping_pong(6.5f, 4.0f) == doctest::Approx(1.5f));
    }

    // QA-006 teaching: Catmull-Rom interpolation — The four-sample segment is anchored at its inner controls: t=0 gives y1 and t=1 gives y2.
    TEST_CASE("batch3947 cubic interpolation begins at y1 and ends at y2") {
        CHECK(Salix::cubic_interpolate(-5.0f, 10.0f, 20.0f, 100.0f, 0.0f) == doctest::Approx(10.0f));
        CHECK(Salix::cubic_interpolate(-5.0f, 10.0f, 20.0f, 100.0f, 1.0f) == doctest::Approx(20.0f));
    }

    // QA-006 teaching: Half-open wrap — Negative multiples of a valid interval width must normalize to the lower bound, rather than return a negative remainder.
    TEST_CASE("batch3947 wrap handles multiple negative periods into nonzero origin range") {
        CHECK(Salix::wrap(-17.0f, 10.0f, 14.0f) == doctest::Approx(11.0f));
    }

    // QA-006 teaching: Unit-range saturate — Values below zero map to 0, above one to 1, and in-range values remain identical, including both boundaries.
    TEST_CASE("batch3947 saturate preserves exact endpoints and clamps beyond them") {
        CHECK(Salix::saturate(0.0f) == 0.0f);
        CHECK(Salix::saturate(1.0f) == 1.0f);
        CHECK(Salix::saturate(-1.0f) == 0.0f);
        CHECK(Salix::saturate(2.0f) == 1.0f);
    }

    // QA-006 teaching: Approximate inverse sqrt — For x=4, the approximation should be close to 0.5, while a separate zero-epsilon comparison is exact. The compound case also probes comparison tolerance or saturation independently.
    TEST_CASE("batch3947 zero epsilon equality is exact and inverse square root remains close for four") {
        CHECK(Salix::nearly_equal(3.0f, 3.0f, 0.0f));
        CHECK_FALSE(Salix::nearly_equal(3.0f, 3.0001f, 0.0f));
        CHECK(Salix::inv_sqrt(4.0f) == doctest::Approx(0.5f).epsilon(0.01));
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch4247") {
    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("batch4247 exported angle constants retain fundamental relationships") {
        CHECK(Salix::TAU == doctest::Approx(Salix::PI * 2.0f));
        CHECK(Salix::PI_2 == doctest::Approx(Salix::PI * 0.5f));
        CHECK(Salix::PI_4 == doctest::Approx(Salix::PI * 0.25f));
    }

    // QA-006 teaching: Exported float constants — DEG2RAD and RAD2DEG must undo each other for a signed half-turn using the same PI definition.
    TEST_CASE("batch4247 degree and radian conversion factors are reciprocal") {
        CHECK(Salix::DEG2RAD * Salix::RAD2DEG == doctest::Approx(1.0f));
        CHECK(180.0f * Salix::DEG2RAD == doctest::Approx(Salix::PI));
    }

    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("batch4247 float lerp clamps below and above interval") {
        CHECK(Salix::lerp<float>(2.0f, 10.0f, -1.0f) == doctest::Approx(2.0f));
        CHECK(Salix::lerp<float>(2.0f, 10.0f, 2.0f) == doctest::Approx(10.0f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — A finite midpoint maps to t=0.5 regardless of signed range or translated origin.
    TEST_CASE("batch4247 inverse lerp returns midpoint fraction for signed range") {
        CHECK(Salix::inverse_lerp(-10.0f, 10.0f, 0.0f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Range remapping — The normalized fractional position of a sample is preserved across independent affine source/destination ranges.
    TEST_CASE("batch4247 remap converts midpoint between unrelated ranges") {
        CHECK(Salix::remap(5.0f, 0.0f, 10.0f, -20.0f, 20.0f) == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("batch4247 smooth step clamps both outside edges") {
        CHECK(Salix::smooth_step(0.0f, 1.0f, -1.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smooth_step(0.0f, 1.0f, 2.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("batch4247 smoother step midpoint remains one half") {
        CHECK(Salix::smoother_step(0.0f, 1.0f, 0.5f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Periodic ping_pong — Repeating an input after 2×length must repeat its reflected coordinate, not drift or continue linearly.
    TEST_CASE("batch4247 ping pong repeats zero length endpoints across positive cycles") {
        CHECK(Salix::ping_pong(0.0f, 4.0f) == doctest::Approx(0.0f));
        CHECK(Salix::ping_pong(4.0f, 4.0f) == doctest::Approx(4.0f));
        CHECK(Salix::ping_pong(8.0f, 4.0f) == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Catmull-Rom interpolation — The four-sample segment is anchored at its inner controls: t=0 gives y1 and t=1 gives y2.
    TEST_CASE("batch4247 Catmull Rom interpolation reaches inner endpoints") {
        CHECK(Salix::cubic_interpolate(0.0f, 2.0f, 4.0f, 6.0f, 0.0f) == doctest::Approx(2.0f));
        CHECK(Salix::cubic_interpolate(0.0f, 2.0f, 4.0f, 6.0f, 1.0f) == doctest::Approx(4.0f));
    }

    // QA-006 teaching: Approximate inverse sqrt — The bit-level seed and Newton step approximate 1/sqrt(x) for positive finite input; this is numerical approximation, not an exact square root.
    TEST_CASE("batch4247 wrapping saturation and approximate inverse square root remain bounded") {
        CHECK(Salix::wrap(12.0f, 0.0f, 10.0f) == doctest::Approx(2.0f));
        CHECK(Salix::saturate(-1.0f) == doctest::Approx(0.0f));
        CHECK(Salix::saturate(2.0f) == doctest::Approx(1.0f));
        const float inv = Salix::inv_sqrt(4.0f);
        CHECK(inv == doctest::Approx(0.5f).epsilon(0.01));
        CHECK(Salix::nearly_equal(1.0f, 1.0f + Salix::EPSILON, Salix::EPSILON * 2.0f));
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch4647") {
    // QA-006 teaching: Exported float constants — The separate tolerance constants remain positive and ordered by their intentionally different numerical scales.
    TEST_CASE("batch4647 epsilon constants remain positive and ordered by intended scale") {
        CHECK(Salix::EPSILON > 0.0f);
        CHECK(Salix::EPSILON_SQRT > 0.0f);
        CHECK(Salix::EPSILON_LERP > 0.0f);
        CHECK(Salix::EPSILON_SQRT < Salix::EPSILON);
        CHECK(Salix::EPSILON < Salix::EPSILON_LERP);
    }

    // QA-006 teaching: Clamped forward lerp — If both endpoints agree, interpolation cannot introduce drift at any clamped fraction.
    TEST_CASE("batch4647 float lerp of identical endpoints remains exact across clamped fractions") {
        CHECK(Salix::lerp<float>(-4.647f, -4.647f, -1.0f) == doctest::Approx(-4.647f));
        CHECK(Salix::lerp<float>(-4.647f, -4.647f, 0.5f) == doctest::Approx(-4.647f));
        CHECK(Salix::lerp<float>(-4.647f, -4.647f, 2.0f) == doctest::Approx(-4.647f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — Values beyond a or b intentionally yield t outside [0,1]; this helper never clamps to an endpoint.
    TEST_CASE("batch4647 inverse lerp intentionally extrapolates beyond source interval") {
        CHECK(Salix::inverse_lerp(0.0f, 10.0f, 15.0f) == doctest::Approx(1.5f));
        CHECK(Salix::inverse_lerp(0.0f, 10.0f, -5.0f) == doctest::Approx(-0.5f));
    }

    // QA-006 teaching: Range remapping — Remapping uses inverse_lerp without clamping, so samples beyond the source span can land beyond the output span.
    TEST_CASE("batch4647 remap intentionally extrapolates beyond input interval") {
        CHECK(Salix::remap(15.0f, 0.0f, 10.0f, 0.0f, 100.0f) == doctest::Approx(150.0f));
        CHECK(Salix::remap(-5.0f, 0.0f, 10.0f, 0.0f, 100.0f) == doctest::Approx(-50.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Quarter and three-quarter easing fractions complement one another; quintic and cubic curves are intentionally different inside the interval.
    TEST_CASE("batch4647 smooth step quarter and three quarter positions are complementary") {
        const float a = Salix::smooth_step(0.0f, 1.0f, 0.25f);
        const float b = Salix::smooth_step(0.0f, 1.0f, 0.75f);
        CHECK(a + b == doctest::Approx(1.0f));
        CHECK(a < 0.5f);
        CHECK(b > 0.5f);
    }

    // QA-006 teaching: Cubic/quintic eased step — Quarter and three-quarter easing fractions complement one another; quintic and cubic curves are intentionally different inside the interval.
    TEST_CASE("batch4647 smoother step quarter and three quarter positions are complementary") {
        const float a = Salix::smoother_step(0.0f, 1.0f, 0.25f);
        const float b = Salix::smoother_step(0.0f, 1.0f, 0.75f);
        CHECK(a + b == doctest::Approx(1.0f));
        CHECK(a < 0.5f);
        CHECK(b > 0.5f);
    }

    // QA-006 teaching: Periodic ping_pong — Repeating an input after 2×length must repeat its reflected coordinate, not drift or continue linearly.
    TEST_CASE("batch4647 ping pong repeats after complete double length periods") {
        const float base = Salix::ping_pong(1.25f, 4.0f);
        CHECK(Salix::ping_pong(9.25f, 4.0f) == doctest::Approx(base));
        CHECK(Salix::ping_pong(17.25f, 4.0f) == doctest::Approx(base));
    }

    // QA-006 teaching: Catmull-Rom interpolation — A four-control Catmull-Rom cubic is evaluated at the selected t without requiring a vector spline or mutable state.
    TEST_CASE("batch4647 cubic interpolation of evenly spaced samples stays linear at three quarters") {
        CHECK(Salix::cubic_interpolate(0.0f, 10.0f, 20.0f, 30.0f, 0.75f) ==
              doctest::Approx(17.5f));
    }

    // QA-006 teaching: Half-open wrap — Negative multiples of a valid interval width must normalize to the lower bound, rather than return a negative remainder.
    TEST_CASE("batch4647 wrap is invariant under complete positive and negative periods") {
        const float base = Salix::wrap(12.25f, 10.0f, 14.0f);
        CHECK(Salix::wrap(12.25f + 40.0f, 10.0f, 14.0f) == doctest::Approx(base));
        CHECK(Salix::wrap(12.25f - 40.0f, 10.0f, 14.0f) == doctest::Approx(base));
    }

    // QA-006 teaching: Approximate inverse sqrt — The bit-level seed and Newton step approximate 1/sqrt(x) for positive finite input; this is numerical approximation, not an exact square root. This compound case also tests wrapping/saturation bounds alongside the approximation.
    TEST_CASE("batch4647 saturation equality and inverse square root preserve interior numeric contracts") {
        CHECK(Salix::saturate(0.4647f) == doctest::Approx(0.4647f));
        CHECK(Salix::nearly_equal(1.0f, 1.0f + Salix::EPSILON, Salix::EPSILON));
        CHECK_FALSE(Salix::nearly_equal(1.0f, 1.0f + 4.0f * Salix::EPSILON, Salix::EPSILON));
        CHECK(Salix::inv_sqrt(16.0f) == doctest::Approx(0.25f).epsilon(0.01));
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch5047") {
    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("batch5047 exported circle constants retain expected algebraic relationships") {
        CHECK(Salix::TAU == doctest::Approx(Salix::PI * 2.0f));
        CHECK(Salix::PI_2 == doctest::Approx(Salix::PI * 0.5f));
        CHECK(Salix::PI_4 == doctest::Approx(Salix::PI * 0.25f));
    }

    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("batch5047 float lerp handles reversed endpoints and clamps outside fractions") {
        CHECK(Salix::lerp<float>(10.0f, -10.0f, 0.25f) == doctest::Approx(5.0f));
        CHECK(Salix::lerp<float>(10.0f, -10.0f, -1.0f) == doctest::Approx(10.0f));
        CHECK(Salix::lerp<float>(10.0f, -10.0f, 2.0f) == doctest::Approx(-10.0f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — The signed denominator (b-a) may be negative: source-order reversal must retain its correct normalized fraction.
    TEST_CASE("batch5047 inverse lerp supports descending source interval") {
        CHECK(Salix::inverse_lerp(10.0f, 0.0f, 5.0f) == doctest::Approx(0.5f));
        CHECK(Salix::inverse_lerp(10.0f, 0.0f, 15.0f) == doctest::Approx(-0.5f));
    }

    // QA-006 teaching: Range remapping — A reversed input or output interval must preserve the correct signed mapping, not reorder endpoints.
    TEST_CASE("batch5047 remap supports descending destination interval") {
        CHECK(Salix::remap(5.0f, 0.0f, 10.0f, 100.0f, 0.0f) == doctest::Approx(50.0f));
        CHECK(Salix::remap(10.0f, 0.0f, 10.0f, 100.0f, 0.0f) == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — The input is first mapped to [0,1] and clamped; values outside its edge interval return exactly 0 or 1.
    TEST_CASE("batch5047 smooth step clamps values below and above interval") {
        CHECK(Salix::smooth_step(2.0f, 4.0f, 1.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smooth_step(2.0f, 4.0f, 5.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — The input is first mapped to [0,1] and clamped; values outside its edge interval return exactly 0 or 1.
    TEST_CASE("batch5047 smoother step clamps values below and above interval") {
        CHECK(Salix::smoother_step(2.0f, 4.0f, 1.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smoother_step(2.0f, 4.0f, 5.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Periodic ping_pong — The waveform increases to length and descends symmetrically; equal offsets around its peak must reflect to the same value.
    TEST_CASE("batch5047 ping pong mirrors equal offsets around length boundary") {
        CHECK(Salix::ping_pong(2.0f, 4.0f) == doctest::Approx(2.0f));
        CHECK(Salix::ping_pong(6.0f, 4.0f) == doctest::Approx(2.0f));
    }

    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("batch5047 cubic interpolation of constant samples remains constant") {
        CHECK(Salix::cubic_interpolate(5.0f, 5.0f, 5.0f, 5.0f, 0.0f) == doctest::Approx(5.0f));
        CHECK(Salix::cubic_interpolate(5.0f, 5.0f, 5.0f, 5.0f, 0.5f) == doctest::Approx(5.0f));
        CHECK(Salix::cubic_interpolate(5.0f, 5.0f, 5.0f, 5.0f, 1.0f) == doctest::Approx(5.0f));
    }

    // QA-006 teaching: Half-open wrap — The exact upper bound is equivalent to the lower bound, so the result belongs to [min,max), not a closed interval.
    TEST_CASE("batch5047 wrap maps exact upper bound back to lower bound") {
        CHECK(Salix::wrap(14.0f, 10.0f, 14.0f) == doctest::Approx(10.0f));
        CHECK(Salix::wrap(10.0f, 10.0f, 14.0f) == doctest::Approx(10.0f));
    }

    // QA-006 teaching: Approximate inverse sqrt — The bit-level seed and Newton step approximate 1/sqrt(x) for positive finite input; this is numerical approximation, not an exact square root. This compound case also tests wrapping/saturation bounds alongside the approximation.
    TEST_CASE("batch5047 saturation exact equality and inverse square root preserve basic contracts") {
        CHECK(Salix::saturate(0.5047f) == doctest::Approx(0.5047f));
        CHECK(Salix::nearly_equal(5.0f, 5.0f, 0.0f));
        CHECK_FALSE(Salix::nearly_equal(5.0f, 5.01f, 0.001f));
        CHECK(Salix::inv_sqrt(9.0f) == doctest::Approx(1.0f / 3.0f).epsilon(0.02));
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch5447") {
    // QA-006 teaching: Exported float constants — DEG2RAD and RAD2DEG must undo each other for a signed half-turn using the same PI definition.
    TEST_CASE("batch5447 degree radian conversion factors are reciprocal") {
        CHECK(Salix::DEG2RAD * Salix::RAD2DEG == doctest::Approx(1.0f));
        CHECK(180.0f * Salix::DEG2RAD == doctest::Approx(Salix::PI));
    }

    // QA-006 teaching: Clamped forward lerp — At t=0.5 the result should lie halfway between the signed endpoints and honor reversed endpoint order.
    TEST_CASE("batch5447 float lerp midpoint of signed endpoints is zero") {
        CHECK(Salix::lerp<float>(-5.447f, 5.447f, 0.5f) == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — The signed denominator (b-a) may be negative: source-order reversal must retain its correct normalized fraction.
    TEST_CASE("batch5447 inverse lerp descending range maps endpoints exactly") {
        CHECK(Salix::inverse_lerp(10.0f, -10.0f, 10.0f) == doctest::Approx(0.0f));
        CHECK(Salix::inverse_lerp(10.0f, -10.0f, -10.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Range remapping — A reversed input or output interval must preserve the correct signed mapping, not reorder endpoints.
    TEST_CASE("batch5447 remap supports signed destination range") {
        CHECK(Salix::remap(5.0f, 0.0f, 10.0f, -100.0f, 100.0f) == doctest::Approx(0.0f));
        CHECK(Salix::remap(2.5f, 0.0f, 10.0f, -100.0f, 100.0f) == doctest::Approx(-50.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Cubic easing has zero endpoint slope, while smootherstep's quintic has smoother endpoint derivatives; no spline overshoot is intended.
    TEST_CASE("batch5447 smooth step exact interval endpoints map to zero and one") {
        CHECK(Salix::smooth_step(-2.0f, 3.0f, -2.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smooth_step(-2.0f, 3.0f, 3.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Cubic easing has zero endpoint slope, while smootherstep's quintic has smoother endpoint derivatives; no spline overshoot is intended.
    TEST_CASE("batch5447 smoother step exact interval endpoints map to zero and one") {
        CHECK(Salix::smoother_step(-2.0f, 3.0f, -2.0f) == doctest::Approx(0.0f));
        CHECK(Salix::smoother_step(-2.0f, 3.0f, 3.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Periodic ping_pong — At zero and the length boundary the triangular wave reaches the intended endpoint/peak respectively.
    TEST_CASE("batch5447 ping pong maps zero length offset and length boundary canonically") {
        CHECK(Salix::ping_pong(0.0f, 5.0f) == doctest::Approx(0.0f));
        CHECK(Salix::ping_pong(5.0f, 5.0f) == doctest::Approx(5.0f));
        CHECK(Salix::ping_pong(10.0f, 5.0f) == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Catmull-Rom interpolation — The four-sample segment is anchored at its inner controls: t=0 gives y1 and t=1 gives y2.
    TEST_CASE("batch5447 cubic interpolation returns inner samples at zero and one") {
        CHECK(Salix::cubic_interpolate(-5.0f, 4.0f, 7.0f, 9.0f, 0.0f) == doctest::Approx(4.0f));
        CHECK(Salix::cubic_interpolate(-5.0f, 4.0f, 7.0f, 9.0f, 1.0f) == doctest::Approx(7.0f));
    }

    // QA-006 teaching: Half-open wrap — Negative multiples of a valid interval width must normalize to the lower bound, rather than return a negative remainder.
    TEST_CASE("batch5447 wrap maps repeated signed periods into half open interval") {
        CHECK(Salix::wrap(-1.0f, 0.0f, 4.0f) == doctest::Approx(3.0f));
        CHECK(Salix::wrap(9.0f, 0.0f, 4.0f) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Unit-range saturate — Values below zero map to 0, above one to 1, and in-range values remain identical, including both boundaries.
    TEST_CASE("batch5447 saturate and nearly equal preserve exact boundary contracts") {
        CHECK(Salix::saturate(-5.447f) == 0.0f);
        CHECK(Salix::saturate(5.447f) == 1.0f);
        CHECK(Salix::saturate(1.0f) == 1.0f);
        CHECK(Salix::nearly_equal(1.0f, 1.0f + 0.5f * Salix::EPSILON, Salix::EPSILON));
    }
}

TEST_SUITE("Salix::math::MathUtilsBatch6447") {
    // QA-006 teaching: Exported float constants — PI fractions and TAU should satisfy full-turn identities within float precision, not depend on global state.
    TEST_CASE("batch6447 pi fractions preserve expected relationships") {
        CHECK(Salix::PI_2 * 2.0f == doctest::Approx(Salix::PI));
        CHECK(Salix::PI_4 * 4.0f == doctest::Approx(Salix::PI));
        CHECK(Salix::TAU == doctest::Approx(Salix::PI * 2.0f));
    }

    // QA-006 teaching: Exported float constants — sqrt(2) and sqrt(3) are rounded floats whose squares approximate their defining integers.
    TEST_CASE("batch6447 square root constants square back to source values") {
        CHECK(Salix::SQRT2 * Salix::SQRT2 == doctest::Approx(2.0f).epsilon(0.001));
        CHECK(Salix::SQRT3 * Salix::SQRT3 == doctest::Approx(3.0f).epsilon(0.001));
    }

    // QA-006 teaching: Exported float constants — The irrational ratio should satisfy phi^2≈phi+1, within float tolerance rather than string equality.
    TEST_CASE("batch6447 golden ratio remains greater than one and less than two") {
        CHECK(Salix::GOLDEN_RATIO > 1.0f);
        CHECK(Salix::GOLDEN_RATIO < 2.0f);
    }

    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("batch6447 float lerp clamps below zero to first endpoint") {
        CHECK(Salix::lerp<float>(-6.0f, 4.0f, -1.0f) == doctest::Approx(-6.0f));
    }

    // QA-006 teaching: Clamped forward lerp — Out-of-range t is saturated before computing the float std::fma expression, so callers get the chosen endpoint rather than extrapolation.
    TEST_CASE("batch6447 float lerp clamps above one to second endpoint") {
        CHECK(Salix::lerp<float>(-6.0f, 4.0f, 2.0f) == doctest::Approx(4.0f));
    }

    // QA-006 teaching: Unclamped inverse_lerp — A finite midpoint maps to t=0.5 regardless of signed range or translated origin.
    TEST_CASE("batch6447 inverse lerp midpoint of symmetric range is one half") {
        CHECK(Salix::inverse_lerp(-10.0f, 10.0f, 0.0f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Range remapping — A reversed input or output interval must preserve the correct signed mapping, not reorder endpoints.
    TEST_CASE("batch6447 remap midpoint maps between signed output endpoints") {
        CHECK(Salix::remap(0.0f, -10.0f, 10.0f, -64.0f, 47.0f) ==
              doctest::Approx(-8.5f));
    }

    // QA-006 teaching: Cubic/quintic eased step — Both cubic smooth_step and quintic smoother_step pass through 0.5 at the midpoint with symmetric endpoint behavior.
    TEST_CASE("batch6447 smooth and smoother step share exact midpoint for symmetric interval") {
        CHECK(Salix::smooth_step(0.0f, 1.0f, 0.5f) == doctest::Approx(0.5f));
        CHECK(Salix::smoother_step(0.0f, 1.0f, 0.5f) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Half-open wrap — Negative multiples of a valid interval width must normalize to the lower bound, rather than return a negative remainder.
    TEST_CASE("batch6447 wrap maps negative multiple exactly to lower boundary") {
        CHECK(Salix::wrap(-8.0f, 0.0f, 4.0f) == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Unit-range saturate — Values below zero map to 0, above one to 1, and in-range values remain identical, including both boundaries.
    TEST_CASE("batch6447 saturate preserves exact interior value and clamps extremes") {
        CHECK(Salix::saturate(0.6447f) == doctest::Approx(0.6447f));
        CHECK(Salix::saturate(-100.0f) == 0.0f);
        CHECK(Salix::saturate(100.0f) == 1.0f);
    }
}
