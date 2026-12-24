#ifndef RBTREE_H
#define RBTREE_H

#define RED   0
#define BLACK 1

struct rbtree {
    int key;
    int color;
    struct rbtree *left;
    struct rbtree *right;
    struct rbtree *parent;
};

struct rbtree *rbtree_add(struct rbtree *root, int key);
struct rbtree *rbtree_lookup(struct rbtree *root, int key);
struct rbtree *rbtree_delete(struct rbtree *root, int key);
void rbtree_free(struct rbtree *root);

#endif