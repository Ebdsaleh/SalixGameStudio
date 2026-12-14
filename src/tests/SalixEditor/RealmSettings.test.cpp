// Tests for Editor/RealmSettings.
#include "fixtures/RealmFixtures.h"
#include <Editor/RealmSettings.h>
namespace {
using namespace EditorCri;

}
// Test contract: RealmSettings holds editable world-bound policy, not live Realm state. These tests distinguish bounds enablement from retained size and verify numeric safety and tolerant equality for UI dirty-state comparisons.
TEST_SUITE("EditorCRI003_RealmSettings") {
    // Why: The default factory chooses enabled bounds and the documented 1000-unit size, providing a predictable workspace canvas.
    TEST_CASE("CRI003 RealmSettings: default factory enables bounds at documented size") {
        auto r=RealmSettings::Default();CHECK(r.use_realm_bounds);CHECK(r.realm_size==1000);
    }

    // Why: Invalid negative or zero bound sizes are clamped at construction, avoiding degenerate world extents.
    TEST_CASE("CRI003 RealmSettings: constructor clamps negative and zero realm sizes") {
        CHECK(RealmSettings(true,-3).realm_size==1);CHECK(RealmSettings(true,0).realm_size==1);
    }

    // Why: Disabling bounds does not erase the chosen size; re-enabling should recover the user's earlier configuration.
    TEST_CASE("CRI003 RealmSettings: disabled bounds still retain configured size") {
        RealmSettings r(false,42);CHECK_FALSE(r.use_realm_bounds);CHECK(r.realm_size==42);
    }

    // Why: After direct inspector edits, validate prevents a negative bound size from persisting into layout.
    TEST_CASE("CRI003 RealmSettings: runtime validation clamps edited negative size") {
        RealmSettings r;r.realm_size=-9;r.validate();CHECK(r.realm_size==1);
    }

    // Why: A large positive size stays intact when bounds are disabled; validation does not arbitrarily cap valid data.
    TEST_CASE("CRI003 RealmSettings: runtime validation preserves valid large size") {
        RealmSettings r(false,4500);r.validate();CHECK(r.realm_size==4500);CHECK_FALSE(r.use_realm_bounds);
    }

    // Why: Two equivalent settings values compare equal, supporting stable editor change detection.
    TEST_CASE("CRI003 RealmSettings: identical values compare equal") {
        RealmSettings a(true,20),b(true,20);CHECK(a==b);CHECK_FALSE(a!=b);
    }

    // Why: Changing only the bounds toggle must change equality even when numerical sizes agree.
    TEST_CASE("CRI003 RealmSettings: bounds toggle changes equality independent of size") {
        RealmSettings a(true,20),b(false,20);CHECK(a!=b);CHECK_FALSE(a==b);
    }

    // Why: Small floating-point differences compare symmetrically within the intended tolerance, avoiding spurious dirty flags.
    TEST_CASE("CRI003 RealmSettings: near equal sizes compare symmetrically") {
        RealmSettings a(true,2),b(true,2.00005f);CHECK(a==b);CHECK(b==a);
    }

    // Why: A meaningfully larger size difference must compare unequal in both directions.
    TEST_CASE("CRI003 RealmSettings: larger size difference compares unequal symmetrically") {
        RealmSettings a(false,2),b(false,2.001f);CHECK(a!=b);CHECK(b!=a);
    }

    // Why: Constructor normalization and explicit validate produce equivalent values for the same invalid size.
    TEST_CASE("CRI003 RealmSettings: validate normalizes edited and constructed invalid size consistently") {
        RealmSettings a(true,-5),b;b.realm_size=0;b.validate();CHECK(a==b);CHECK(b.realm_size==1);
    }
}
