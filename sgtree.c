#include <stdlib.h>
#include <math.h>
#include <limits.h>
#include "sgtree.h"

#define SG_DEFAULT_ALPHA 0.67

static struct sg_node *sg_node_new(int key) {
    struct sg_node *n = malloc(sizeof(*n));
    if (!n) return NULL;
    n->key = key;
    n->size = 1;
    n->left = n->right = NULL;
    return n;
}

static int sg_size(struct sg_node *n) {
    return n ? n->size : 0;
}

struct sg_tree *sgtree_create_alpha(double alpha) {
    struct sg_tree *t = malloc(sizeof(*t));
    if (!t) return NULL;
    t->root = NULL;
    t->size = 0;
    t->max_size = 0;
    t->alpha = alpha;
    return t;
}

struct sg_tree *sgtree_create(void) {
    return sgtree_create_alpha(SG_DEFAULT_ALPHA);
}

static void sg_flatten(struct sg_node *n, struct sg_node **arr, int *idx) {
    if (!n) return;
    sg_flatten(n->left, arr, idx);
    arr[(*idx)++] = n;
    sg_flatten(n->right, arr, idx);
}

static struct sg_node *sg_build(struct sg_node **arr, int lo, int hi) {
    if (lo > hi) return NULL;
    int mid = lo + (hi - lo) / 2;
    struct sg_node *n = arr[mid];
    n->left = sg_build(arr, lo, mid - 1);
    n->right = sg_build(arr, mid + 1, hi);
    n->size = sg_size(n->left) + sg_size(n->right) + 1;
    return n;
}

static struct sg_node *sg_rebuild(struct sg_node *root) {
    if (!root) return NULL;
    int n = sg_size(root);
    struct sg_node **arr = malloc((size_t)n * sizeof(*arr));
    if (!arr) return root;
    int idx = 0;
    sg_flatten(root, arr, &idx);
    struct sg_node *new_root = sg_build(arr, 0, n - 1);
    free(arr);
    return new_root;
}

static int sg_max_depth(int n, double alpha) {
    if (n <= 1) return 0;
    if (alpha >= 1.0) return INT_MAX;
    return (int)(log((double)n) / log(1.0 / alpha) + 1e-9);
}

static void sg_fix_tree(struct sg_tree *tree, struct sg_node *parent, struct sg_node *scapegoat) {
    if (scapegoat == tree->root) {
        tree->root = sg_rebuild(tree->root);
    } else if (parent) {
        struct sg_node *rebuilt = sg_rebuild(scapegoat);
        if (parent->left == scapegoat) parent->left = rebuilt;
        else parent->right = rebuilt;
    }
}

static int sg_insert_rec(struct sg_node *n, struct sg_node *parent, int key,
                         int depth, int max_depth, double alpha,
                         struct sg_node **scapegoat, struct sg_node **sg_parent) {
    if (key == n->key) return -1;

    int ins_depth = -1;
    if (key < n->key) {
        if (!n->left) {
            n->left = sg_node_new(key);
            if (!n->left) return -1;
            ins_depth = depth + 1;
        } else {
            ins_depth = sg_insert_rec(n->left, n, key, depth + 1, max_depth, alpha, scapegoat, sg_parent);
        }
    } else {
        if (!n->right) {
            n->right = sg_node_new(key);
            if (!n->right) return -1;
            ins_depth = depth + 1;
        } else {
            ins_depth = sg_insert_rec(n->right, n, key, depth + 1, max_depth, alpha, scapegoat, sg_parent);
        }
    }

    if (ins_depth != -1) {
        n->size++;
        if (ins_depth > max_depth) {
            if (sg_size(n->left) > alpha * n->size || sg_size(n->right) > alpha * n->size) {
                *scapegoat = n;
                *sg_parent = parent;
            }
        }
    }
    return ins_depth;
}

void sgtree_insert(struct sg_tree *tree, int key) {
    if (!tree) return;

    if (!tree->root) {
        tree->root = sg_node_new(key);
        if (tree->root) {
            tree->size = 1;
            tree->max_size = 1;
        }
        return;
    }

    
    if (tree->alpha >= 1.0) {
        struct sg_node *curr = tree->root;
        while (1) {
            if (key == curr->key) return;
            if (key < curr->key) {
                if (!curr->left) {
                    curr->left = sg_node_new(key);
                    if (curr->left) {
                        tree->size++;
                        if (tree->size > tree->max_size) tree->max_size = tree->size;
                    }
                    return;
                }
                curr = curr->left;
            } else {
                if (!curr->right) {
                    curr->right = sg_node_new(key);
                    if (curr->right) {
                        tree->size++;
                        if (tree->size > tree->max_size) tree->max_size = tree->size;
                    }
                    return;
                }
                curr = curr->right;
            }
        }
    }

    int max_d = sg_max_depth(tree->size + 1, tree->alpha);
    struct sg_node *scapegoat = NULL;
    struct sg_node *sg_parent = NULL;

    int ins_depth = sg_insert_rec(tree->root, NULL, key, 0, max_d, tree->alpha, &scapegoat, &sg_parent);

    if (ins_depth != -1) {
        tree->size++;
        if (tree->size > tree->max_size) tree->max_size = tree->size;
        if (scapegoat) {
            sg_fix_tree(tree, sg_parent, scapegoat);
        }
    }
}

struct sg_node *sgtree_lookup(struct sg_tree *tree, int key) {
    if (!tree) return NULL;
    struct sg_node *c = tree->root;
    while (c) {
        if (key == c->key) return c;
        c = (key < c->key) ? c->left : c->right;
    }
    return NULL;
}

static void sg_collect(struct sg_node *n, struct sg_node **arr, int *idx) {
    if (!n) return;
    sg_collect(n->left, arr, idx);
    arr[(*idx)++] = n;
    sg_collect(n->right, arr, idx);
}

void sgtree_delete(struct sg_tree *tree, int key) {
    if (!tree || !tree->root) return;
    struct sg_node *p = NULL, *c = tree->root;
    while (c && c->key != key) {
        p = c;
        c = (key < c->key) ? c->left : c->right;
    }
    if (!c) return;

    if (!c->left || !c->right) {
        struct sg_node *child = c->left ? c->left : c->right;
        if (!p) tree->root = child;
        else if (p->left == c) p->left = child;
        else p->right = child;
        free(c);
    } else {
        struct sg_node *succ_p = c, *succ = c->right;
        while (succ->left) { succ_p = succ; succ = succ->left; }
        c->key = succ->key;
        if (succ_p == c) succ_p->right = succ->right;
        else succ_p->left = succ->right;
        free(succ);
    }
    tree->size--;

    if (tree->alpha < 1.0 && tree->size < tree->alpha * tree->max_size) {
        int n = tree->size;
        if (n == 0) { tree->root = NULL; tree->max_size = 0; return; }
        struct sg_node **arr = malloc((size_t)n * sizeof(*arr));
        if (arr) {
            int idx = 0;
            sg_collect(tree->root, arr, &idx);
            tree->root = sg_build(arr, 0, n - 1);
            free(arr);
        }
        tree->max_size = tree->size;
    }
}

int sgtree_height(struct sg_tree *tree) {
    if (!tree || !tree->root || tree->size <= 0) return 0;
    struct sg_node **stack = malloc((size_t)tree->size * sizeof(*stack));
    int *depths = malloc((size_t)tree->size * sizeof(*depths));
    if (!stack || !depths) {
        free(stack);
        free(depths);
        return -1;
    }

    int top = 0;
    int max_h = 0;
    stack[top] = tree->root;
    depths[top] = 1;
    top++;

    while (top > 0) {
        top--;
        struct sg_node *cur = stack[top];
        int d = depths[top];
        if (d > max_h) max_h = d;
        if (cur->left) {
            stack[top] = cur->left;
            depths[top] = d + 1;
            top++;
        }
        if (cur->right) {
            stack[top] = cur->right;
            depths[top] = d + 1;
            top++;
        }
    }

    free(stack);
    free(depths);
    return max_h;
}

void sgtree_free(struct sg_tree *tree) {
    if (!tree) return;
    struct sg_node *curr = tree->root;
    while (curr) {
        if (curr->left) {
            struct sg_node *left = curr->left;
            curr->left = left->right;
            left->right = curr;
            curr = left;
        } else {
            struct sg_node *right = curr->right;
            free(curr);
            curr = right;
        }
    }
    free(tree);
}
