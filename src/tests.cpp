#ifndef UNITY_H
#define UNITY_H
#include "unity.h"
#endif

#include "code.hpp"
#include <cstdio>
#include <fstream>
#include <string>

// The sample tree used in many tests:  10 (left 5 (left 3, right 7), right 20)
// Build it with setRoot / addLeft / addRight.
// Temporary files: choose a file name, and remove it at the end with std::remove(name).

// ============================================================
// PART 1 Tests: text views
// ============================================================

/// Create an EMPTY BinaryTree.
/// Verify that formatSideways(), formatLevelOrder() and formatDfs() all return "".
void test_format_empty_tree_is_empty_string(void)
{
    BinaryTree tree;

    std::string sideways = tree.formatSideways();
    std::string level = tree.formatLevelOrder();
    std::string dfs = tree.formatDfs();

    TEST_ASSERT_EQUAL_STRING("", sideways.c_str());
    TEST_ASSERT_EQUAL_STRING("", level.c_str());
    TEST_ASSERT_EQUAL_STRING("", dfs.c_str());
}

/// A tree with ONLY the root 42.
/// Verify formatSideways() returns "--> 42\n".
void test_format_sideways_single_node(void)
{
    BinaryTree tree;
    tree.setRoot(42);

    std::string sideways = tree.formatSideways();
    TEST_ASSERT_EQUAL_STRING("--> 42\n", sideways.c_str());
}

/// Build the sample tree.
/// Verify formatLevelOrder() returns "10\n5 20\n3 7\n".
void test_format_level_order_levels(void)
{
    BinaryTree tree;
    TreeNode *root = tree.setRoot(10);

    TreeNode *node1 = tree.addLeft(root, 5);
    tree.addRight(root, 20);

    tree.addLeft(node1, 3);
    tree.addRight(node1, 7);

    std::string level = tree.formatLevelOrder();

    TEST_ASSERT_EQUAL_STRING("10\n5 20\n3 7\n", level.c_str());
}

/// Build the sample tree.
/// Verify formatDfs() returns "10 5 3 7 20\n".
void test_format_dfs_preorder(void)
{
    BinaryTree tree;
    TreeNode *root = tree.setRoot(10);

    TreeNode *node1 = tree.addLeft(root, 5);
    tree.addRight(root, 20);

    tree.addLeft(node1, 3);
    tree.addRight(node1, 7);

    std::string dfs = tree.formatDfs();

    TEST_ASSERT_EQUAL_STRING("10 5 3 7 20\n", dfs.c_str());
}

// ============================================================
// PART 2 Tests: binary files
// ============================================================

/// Build the sample tree. save() it to a file, then restore it with BinaryTree loaded(filename).
/// Verify loaded.size() is 5 and loaded.preorder() and loaded.inorder() equal those of the original.
/// Remove the file at the end.
void test_save_and_load_roundtrip(void)
{
    BinaryTree tree;
    TreeNode *root = tree.setRoot(10);

    TreeNode *node1 = tree.addLeft(root, 5);
    tree.addRight(root, 20);

    tree.addLeft(node1, 3);
    tree.addRight(node1, 7);

    std::string filename = "test_roundtrip";
    tree.save(filename);

    BinaryTree loaded(filename);

    TEST_ASSERT_EQUAL_INT(5, loaded.size());
    TEST_ASSERT_TRUE(tree.preorder() == loaded.preorder());
    TEST_ASSERT_TRUE(tree.inorder() == loaded.inorder());

    std::remove(filename.c_str());
}

/// Save an EMPTY tree and load it back.
/// Verify the loaded tree is empty() and its size() is 0. Remove the file.
void test_save_and_load_empty_tree(void)
{
    BinaryTree tree;
    std::string filename = "test_empty";
    tree.save(filename);

    BinaryTree loaded(filename);

    TEST_ASSERT_TRUE(loaded.empty());
    TEST_ASSERT_EQUAL_INT(0, loaded.size());

    std::remove(filename.c_str());
}

/// Try to construct a BinaryTree from a file that does not exist.
/// Verify that TreeFileError is thrown (use try / catch and a bool flag).
void test_load_missing_file_throws(void)
{
    bool threw = false;

    try
    {
        {
            BinaryTree loaded("file does not exist");
        }
    }
    catch(const TreeFileError &)
    {
        threw = true;
    }
    
    TEST_ASSERT_TRUE(threw);
}

/// Create a file with std::ofstream (binary) that holds the 4 bytes "XXXX", then a std::int32_t 0
/// and a 0 byte (use write(), not <<). Try to construct a BinaryTree from it.
/// Verify that TreeFileError is thrown. Remove the file.
void test_load_wrong_magic_throws(void)
{
    std::string filename = "test_wrong_magic";
    std::ofstream out(filename, std::ios::binary);

    const char magic[4] = {'X', 'X', 'X', 'X'};
    std::int32_t count = 0;

    out.write(magic, sizeof(magic));
    out.write(reinterpret_cast<const char *>(&count), sizeof(count));
    out.close();

    bool threw = false;
    try
    {
        BinaryTree loaded(filename);
    }
    catch(const TreeFileError &)
    {
        threw = true;
    }

    TEST_ASSERT_TRUE(threw);
    std::remove(filename.c_str());
}
