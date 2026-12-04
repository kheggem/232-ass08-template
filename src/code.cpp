// ============================================================
// CSCI 232 Assignment 08 – Binary Tree: Text Views and Binary Files
// Student Implementation
// ============================================================

#include "code.hpp"
#include <format>
#include <queue>
#include <stack>

// Uncomment the author block below and fill in your name:

std::string AUTHOR_NAME       = "Kade Heggem";
std::string AUTHOR_AUTHORSHIP = "I acknowledge that I have worked on this assignment independently, except where explicitly noted and referenced. Any collaboration or use of external resources has been properly cited. I am fully aware of the consequences of academic dishonesty and agree to abide by the university's academic integrity policy.";

// ===== BEGIN PART 1 (do not remove this marker) =====
// ============================================================
// PART 1: Text views of the tree
// ============================================================
// Return std::string, never print. Build text with std::format, std::to_string and +=.

/// Public entry point: check indent, create the result string, call sidewaysFrom.
/// Throws std::invalid_argument if indent is negative.
std::string BinaryTree::formatSideways(int indent) const
{
    if (indent < 0)
    {
        throw std::invalid_argument("Indent can't be negative");
    }

    std::string result;
    sidewaysFrom(rootPtr, 0, indent, result);

    return result;
}

/// Recursive helper: right subtree first, then the node, then the left subtree.
/// A node at depth 'depth' is printed as  (depth * indent spaces) + "--> " + value + "\n".
void BinaryTree::sidewaysFrom(const TreeNode *node, int depth, int indent, std::string &out)
{
    if (node == nullptr)
    {
        return;
    }

    sidewaysFrom(node->rightPtr, depth + 1, indent, out);

    out += std::format("{}--> {}\n", std::string(depth * indent, ' '), node->value);

    sidewaysFrom(node->leftPtr, depth + 1, indent, out);
}

/// One line per level, values separated by ONE space. Use std::queue<const TreeNode *>.
/// Hint: at the start of every level, q.size() is the number of nodes on that level.
/// Skeleton:  push the root; while the queue is not empty: levelSize = q.size();
///            repeat levelSize times: take the front, pop it, append its value to the line,
///            push its left and right child (when they exist); then append the line and '\n'.
std::string BinaryTree::formatLevelOrder() const
{
    if (rootPtr == nullptr)
    {
        return "";
    }
    
    std::string result;
    std::queue<const TreeNode *> q;

    q.push(rootPtr);

    while (!q.empty())
    {
        int levelSize = q.size();

        for (int i = 0; i < levelSize; i++)
        {
            const TreeNode *current = q.front();
            q.pop();

            if(i > 0)
            {
                result += ' ';
            }

            result += std::to_string(current->value);

            if (current->leftPtr != nullptr)
            {
                q.push(current->leftPtr);
            }

            if (current->rightPtr != nullptr)
            {
                q.push(current->rightPtr);
            }

        }

        result += '\n';
    }

    return result;
}

/// Preorder in ONE line, values separated by ONE space. Use std::stack<const TreeNode *>.
/// Skeleton: the same loop as the level order, with a stack: take the top, pop it, append its
/// value, push the RIGHT child, then push the LEFT child (LIFO: the left one comes out first).
std::string BinaryTree::formatDfs() const
{
    if (rootPtr == nullptr)
    {
        return "";
    }
    
    std::string result;
    std::stack<const TreeNode *> p;

    p.push(rootPtr);

    while (!p.empty())
    {
        const TreeNode *current = p.top();
        p.pop();

        result += std::to_string(current->value);

        if (current->rightPtr != nullptr)
        {
            p.push(current->rightPtr);
        }

        if (current->leftPtr != nullptr)
        {
            p.push(current->leftPtr);
        }

        if (!p.empty())
        {
            result += ' ';
        }
    }

    result += '\n';
    return result;
}
// ===== END PART 1 (do not remove this marker) =====

// ===== BEGIN PART 2 (do not remove this marker) =====
// ============================================================
// PART 2: Binary serialization (write / read, no << and no >>)
// ============================================================

//I used https://cplusplus.com/doc/tutorial%20%20/files/ and https://isocpp.org/wiki/faq/serialization to help me understand file handling

/// Writes ONE position: a 0 byte for a missing child, or a 1 byte + the value (std::int32_t)
/// + the left subtree + the right subtree. Recursive, preorder.
void BinaryTree::writeNode(const TreeNode *node, std::ofstream &out)
{
    std::uint8_t marker = 0;

    if (node != nullptr)
    {
        marker = 1;
    }

    out.write(reinterpret_cast<const char *>(&marker), sizeof(marker));

    if (!out)
    {
        throw TreeFileError("Error writing to file");
    }

    if (node != nullptr)
    {
        std::int32_t value = node->value;

        out.write(reinterpret_cast<const char *>(&value), sizeof(value));

        if (!out)
        {
            throw TreeFileError("Error writing to file");
        }

        writeNode(node->leftPtr, out);
        writeNode(node->rightPtr, out);
    }
}

/// Opens the file (std::ios::binary), writes kMagic, the count as std::int32_t, then the body.
/// Throws TreeFileError if the file cannot be opened or if writing fails (flush, then check the stream).
void BinaryTree::save(const std::string &filename) const
{
    std::ofstream out(filename, std::ios::binary);

    if (!out)
    {
        throw TreeFileError("Could not open the file: " + filename);
    }

    if (count > kMaxNodes)
    {
        throw TreeFileError("Tree has too many nodes");
    }

    out.write(kMagic, sizeof(kMagic));

    std::int32_t nodeCount = static_cast<std::int32_t>(count);

    out.write(reinterpret_cast<const char *>(&nodeCount), sizeof(nodeCount));

    if (!out)
    {
        throw TreeFileError("Error writing to file: " + filename);
    }

    writeNode(rootPtr, out);

    out.flush();

    if (!out)
    {
        throw TreeFileError("Error writing to file: " + filename);
    }
}

/// Reads ONE position into 'slot'. Check the stream after EVERY read. Reject a marker that is
/// neither 0 nor 1 and a body with more nodes than announced. Link the new node into the tree
/// (slot = node) BEFORE reading its children, and set its parentPtr.
void BinaryTree::readNode(std::ifstream &in, TreeNode *parentPtr, TreeNode *&slot,
                          std::int32_t &nodesRead, std::int32_t expectedCount)
{
std::uint8_t marker;

    in.read(reinterpret_cast<char *>(&marker), sizeof(marker));

    if (!in)
    {
        throw TreeFileError("Error reading node marker");
    }

    if (marker != 0 && marker != 1)
    {
        throw TreeFileError("Invalid node marker");
    }

    if (marker == 0)
    {
        slot = nullptr;
        return;
    }

    nodesRead++;

    if (nodesRead > expectedCount)
    {
        throw TreeFileError("Too many nodes in file");
    }

    std::int32_t value;

    in.read(reinterpret_cast<char *>(&value), sizeof(value));

    if (!in)
    {
        throw TreeFileError("Error reading node value");
    }

    slot = new TreeNode(value);
    slot->parentPtr = parentPtr;

    readNode(in, slot, slot->leftPtr, nodesRead, expectedCount);
    readNode(in, slot, slot->rightPtr, nodesRead, expectedCount);
}

/// Restoring constructor. Open the file, check the magic and the count, read the body with
/// readNode, check that nodesRead equals the announced count. Any problem: throw TreeFileError.
/// A half-built tree must be destroyed (try / catch (...) { destroy(newRoot); throw; }).
BinaryTree::BinaryTree(const std::string &filename) : rootPtr(nullptr), count(0)
{
    std::ifstream in(filename, std::ios::binary);

    if (!in)
    {
        throw TreeFileError("Could not open file: " + filename);
    }

    char magic[4];

    in.read(magic, sizeof(magic));

    if (!in)
    {
        throw TreeFileError("Error reading kMagic");
    }

    if (magic[0] != kMagic[0] || magic[1] != kMagic[1] || magic[2] != kMagic[2] || magic[3] != kMagic[3])
    {
        throw TreeFileError("Invalid file identifier");
    }

    std::int32_t expectedCount;

    in.read(reinterpret_cast<char *>(&expectedCount), sizeof(expectedCount));

    if (!in)
    {
        throw TreeFileError("Error reading node count");
    }

    if (expectedCount < 0 || expectedCount > kMaxNodes)
    {
        throw TreeFileError("Invalid node count");
    }

    TreeNode *newRoot = nullptr;
    std::int32_t nodesRead = 0;

    try
    {
        readNode(in, nullptr, newRoot, nodesRead, expectedCount);

        if (nodesRead != expectedCount)
        {
            throw TreeFileError("Node count does not match file header");
        }

        rootPtr = newRoot;
        count = nodesRead;
    }
    catch (...)
    {
        destroy(newRoot);
        throw;
    }
}
// ===== END PART 2 (do not remove this marker) =====

 