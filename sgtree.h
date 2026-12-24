#ifndef SGTREE_H
#define SGTREE_H

struct sg_node {
    int key;
    int size;
    struct sg_node *left;
    struct sg_node *right;
};

struct sg_tree {
    struct sg_node *root;
    int size;
    int max_size;
    double alpha;
};

struct sg_tree *sgtree_create(void);
struct sg_tree *sgtree_create_alpha(double alpha);
void sgtree_insert(struct sg_tree *tree, int key);
struct sg_node *sgtree_lookup(struct sg_tree *tree, int key);
void sgtree_delete(struct sg_tree *tree, int key);
int sgtree_height(struct sg_tree *tree);
void sgtree_free(struct sg_tree *tree);

#endif
