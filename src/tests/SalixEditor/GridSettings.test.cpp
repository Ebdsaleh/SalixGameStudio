// Tests for Editor/GridSettings.
#include "fixtures/RealmFixtures.h"
#include <Editor/GridSettings.h>
#include <limits>
namespace {
using namespace EditorCri;

}
// Test contract: GridSettings is a header-defined authoring value type. Tests demonstrate which inputs are normalized by construction/validate, how major/minor spacing and snapping relate, and how Realm bounds limit the effective drawing grid.
TEST_SUITE("EditorCRI003_GridSettings") {
    // Why: GridSettings::Default supplies the editor's documented size, subdivisions and snapping defaults before a project-specific override.
    TEST_CASE("CRI003 GridSettings: default factory returns documented geometry") {
        auto s=GridSettings::Default();CHECK(s.size==20);CHECK(s.major_division==1);CHECK(s.minor_division==.25f);CHECK(s.snap_enabled);CHECK(s.snap_size==.25f);
    }

    // Why: Construction clamps both negative grid size and an excessively large size, keeping the viewport geometry usable.
    TEST_CASE("CRI003 GridSettings: constructor clamps low and high size") {
        GridSettings low(-5),high(5000);CHECK(low.size==1);CHECK(high.size==1000);
    }

    // Why: Minor subdivision cannot exceed its containing major interval; excessive user input is normalized to a valid fraction.
    TEST_CASE("CRI003 GridSettings: constructor clamps excessive minor division") {
        GridSettings s(20,2,9);CHECK(s.minor_division==1);
    }

    // Why: Snap size is constrained by major division so object snapping does not jump farther than a major grid cell.
    TEST_CASE("CRI003 GridSettings: constructor clamps snap upper bound") {
        GridSettings s(20,2,.5f,true,8);CHECK(s.snap_size==2);
    }

    // Why: After direct field edits, validate repairs negative size and major spacing rather than assuming constructor-only safety.
    TEST_CASE("CRI003 GridSettings: validate corrects too-small size and major division") {
        GridSettings s;s.size=-5;s.major_division=-3;s.validate();CHECK(s.size==1);CHECK(s.major_division==doctest::Approx(.1));
    }

    // Why: Validation caps oversized grid extent and excessive minor interval after an inspector modifies the struct.
    TEST_CASE("CRI003 GridSettings: validate clamps oversized size and minor division") {
        GridSettings s;s.size=1500;s.major_division=2;s.minor_division=9;s.validate();CHECK(s.size==1000);CHECK(s.minor_division==doctest::Approx(1.8));
    }

    // Why: Negative minor/snap edits are replaced with small positive, usable values, preventing inverted or zero spacing.
    TEST_CASE("CRI003 GridSettings: validate clamps negative minor and snap values") {
        GridSettings s;s.minor_division=-2;s.snap_size=-1;s.validate();CHECK(s.minor_division==doctest::Approx(.01));CHECK(s.snap_size==doctest::Approx(.01));
    }

    // Why: Snap distance must be no larger than configured major spacing; validation enforces this relation.
    TEST_CASE("CRI003 GridSettings: validate limits snap to major spacing") {
        GridSettings s;s.major_division=3;s.snap_size=9;s.validate();CHECK(s.snap_size==3);
    }

    // Why: Running validate twice yields the same settings and does not force snapping on when deliberately disabled.
    TEST_CASE("CRI003 GridSettings: validation is idempotent and preserves disabled snapping") {
        GridSettings s;s.snap_enabled=false;s.major_division=2;s.minor_division=4;s.validate();auto before=s;s.validate();CHECK(s.minor_division==before.minor_division);CHECK(s.snap_size==before.snap_size);CHECK_FALSE(s.snap_enabled);
    }

    // Why: The effective grid size depends on both grid configuration and Realm bounds, not the grid size alone.
    TEST_CASE("CRI003 GridSettings: effective grid size depends on realm bounds") {
        GridSettings s(42);CHECK(s.get_effective_size(RealmSettings(true,100))==42);CHECK(s.get_effective_size(RealmSettings(false,100))==std::numeric_limits<float>::max());
    }
}

TEST_SUITE("EditorCRI024_GridSettings") {
    using namespace EditorCri;
    // Why: Zero major spacing is corrected before deriving minor and snap spacing; the constexpr constructor is usable in constant expressions.
    TEST_CASE("CRI024 GridSettings: constructor normalizes zero major before deriving minor and snap") {
        constexpr GridSettings s(20,0,.25f,true,.25f);
        static_assert(s.major_division == .1f, "Grid construction must remain constexpr");
        CHECK(s.major_division==doctest::Approx(.1));
        CHECK(s.minor_division==doctest::Approx(.05));
        CHECK(s.snap_size==doctest::Approx(.1));
    }
    // Why: Negative major interval cannot produce negative minor/snap derived geometry.
    TEST_CASE("CRI024 GridSettings: negative constructor major cannot produce negative intervals") {
        GridSettings s(20,-3,.5f,true,.25f);
        CHECK(s.major_division==doctest::Approx(.1));
        CHECK(s.minor_division==doctest::Approx(.05));
        CHECK(s.snap_size==doctest::Approx(.1));
    }
    // Why: Nonfinite construction inputs fall back to documented valid geometry instead of propagating NaNs into drawing.
    TEST_CASE("CRI024 GridSettings: non-finite constructor geometry restores usable defaults") {
        auto nan=std::numeric_limits<float>::quiet_NaN();
        auto inf=std::numeric_limits<float>::infinity();
        GridSettings s(nan,inf,nan,false,nan);
        CHECK(s.size==20);
        CHECK(s.major_division==1);
        CHECK(s.minor_division==.25f);
        CHECK(s.snap_size==.25f);
        CHECK_FALSE(s.snap_enabled);
    }
    // Why: Post-construction validation repairs an infinite major interval and clamps oversized dependent values.
    TEST_CASE("CRI024 GridSettings: runtime validation repairs non-finite major and oversized intervals") {
        GridSettings s;
        auto inf=std::numeric_limits<float>::infinity();
        s.major_division=inf;s.minor_division=inf;s.snap_size=inf;
        s.validate();
        CHECK(s.major_division==1);
        CHECK(s.minor_division==doctest::Approx(.9));
        CHECK(s.snap_size==1);
        s.validate();
        CHECK(s.minor_division==doctest::Approx(.9));
    }
    // Why: NaN edits are repaired on validation; the renderer must not receive undefined grid dimensions.
    TEST_CASE("CRI024 GridSettings: runtime validation repairs NaN geometry") {
        GridSettings s;
        auto nan=std::numeric_limits<float>::quiet_NaN();
        s.size=nan;s.major_division=nan;s.minor_division=nan;s.snap_size=nan;
        s.validate();
        CHECK(s.size==20);
        CHECK(s.major_division==1);
        CHECK(s.minor_division==.25f);
        CHECK(s.snap_size==.25f);
    }
}
