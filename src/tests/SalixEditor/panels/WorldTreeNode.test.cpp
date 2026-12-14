// Tests for Editor/panels/WorldTreeNode.
#include "../fixtures/RealmFixtures.h"
#include <Editor/panels/WorldTreeNode.h>
namespace {
using namespace EditorCri;
std::shared_ptr<WorldTreeNode> node(uint64_t n){auto p=std::make_shared<WorldTreeNode>();p->entity_id=id(n);return p;}
}
// Test contract: WorldTreeNode is a small header-defined presentation structure. Tests teach recursive tree printing, stable authored IDs, indentation and ordering without constructing a live panel or mutating the Realm.
TEST_SUITE("EditorCRI003_WorldTreeNode") {
    // Why: A newly constructed node has no selected identity and no children; an empty tree is not assigned a fabricated entity ID.
    TEST_CASE("CRI003 WorldTreeNode: new node has invalid ID and no children") {
        WorldTreeNode n;CHECK_FALSE(n.entity_id.is_valid());CHECK(n.children.empty());
    }

    // Why: Printing a leaf emits the stored stable ID and newline only; this is a presentation of identity, not a generated index.
    TEST_CASE("CRI003 WorldTreeNode: leaf prints stable identity") {
        auto n=node(11);CoutCapture out;n->print();CHECK(out.str()=="11\n");
    }

    // Why: Explicit depth adds one tab per level so debugging output matches the authored hierarchy.
    TEST_CASE("CRI003 WorldTreeNode: explicit depth controls indentation") {
        auto n=node(11);CoutCapture out;n->print(2);CHECK(out.str()=="\t\t11\n");
    }

    // Why: Children are visited in insertion order; printing must not sort or reorder sibling identities.
    TEST_CASE("CRI003 WorldTreeNode: recursive print preserves child order") {
        auto n=node(11);n->children={node(12),node(13)};CoutCapture out;n->print();CHECK(out.str()=="11\n\t12\n\t13\n");
    }

    // Why: Three nested nodes demonstrate accumulated indentation through recursive traversal.
    TEST_CASE("CRI003 WorldTreeNode: three levels render increasing depth") {
        auto n=node(11);auto c=node(12);c->children={node(13)};n->children={c};CoutCapture out;n->print();CHECK(out.str()=="11\n\t12\n\t\t13\n");
    }

    // Why: Null child entries are ignored without terminating traversal or dropping later valid siblings.
    TEST_CASE("CRI003 WorldTreeNode: null child skipped without dropping sibling") {
        auto n=node(11);n->children={nullptr,node(12),nullptr};CoutCapture out;n->print();CHECK(out.str()=="11\n\t12\n");
    }

    // Why: An empty component list contributes no output, preventing phantom components in a tree view.
    TEST_CASE("CRI003 WorldTreeNode: empty element list writes no output") {
        WorldTreeNode n;CoutCapture out;n.print_elements_shallow({},"  ");CHECK(out.str().empty());
    }

    // Why: An element line includes its concrete type label and full stable ID at the requested indent.
    TEST_CASE("CRI003 WorldTreeNode: element print shows type and stable ID") {
        WorldTreeNode n;CoutCapture out;n.print_elements_shallow({element("Transform",201)},"  ");CHECK(out.str()=="  * Transform (ID: 201)\n");
    }

    // Why: Multiple element entries print in source vector order; output does not re-sort types alphabetically.
    TEST_CASE("CRI003 WorldTreeNode: multiple elements printed in vector order") {
        WorldTreeNode n;CoutCapture out;n.print_elements_shallow({element("BoxCollider",202),element("Transform",201)},"-");CHECK(out.str()=="-* BoxCollider (ID: 202)\n-* Transform (ID: 201)\n");
    }

    // Why: Repeated printing is observational only; it must not change hierarchy contents or persistent IDs.
    TEST_CASE("CRI003 WorldTreeNode: printing leaves hierarchy and identities unchanged") {
        auto n=node(11);auto c=node(12);n->children={c};CoutCapture out;n->print();n->print();CHECK(out.str()=="11\n\t12\n11\n\t12\n");CHECK(n->children.size()==1);CHECK(n->children[0]==c);CHECK(c->entity_id==id(12));
    }
}
