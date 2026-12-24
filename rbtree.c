#include <stdlib.h>
#include "rbtree.h"

// создание узла
static struct rbtree *rbtree_new(int key) {
    struct rbtree *node = malloc(sizeof(*node));
    if (!node) return NULL;
    node->key = key;
    node->color = RED;
    node->left = NULL;
    node->right = NULL;
    node->parent = NULL;
    return node;
}

// левый поворот
static struct rbtree *left_rotate(struct rbtree *root, struct rbtree *x) {
    struct rbtree *y = x->right;
    x->right = y->left;
    if (y->left) y->left->parent = x;
    y->parent = x->parent;
    if (!x->parent) root = y;
    else if (x == x->parent->left) x->parent->left = y;
    else x->parent->right = y;
    y->left = x;
    x->parent = y;
    return root;
}

// правый поворот
static struct rbtree *right_rotate(struct rbtree *root, struct rbtree *y) {
    struct rbtree *x = y->left;
    y->left = x->right;
    if (x->right) x->right->parent = y;
    x->parent = y->parent;
    if (!y->parent) root = x;
    else if (y == y->parent->right) y->parent->right = x;
    else y->parent->left = x;
    x->right = y;
    y->parent = x;
    return root;
}

// восстановление свойств после добавления
static struct rbtree *rbtree_fixup(struct rbtree *root, struct rbtree *z) {
    while (z->parent && z->parent->color == RED) {
        struct rbtree *g = z->parent->parent;
        if (z->parent == g->left) {
            struct rbtree *u = g->right;
            if (u && u->color == RED) {
                z->parent->color = BLACK;
                u->color = BLACK;
                g->color = RED;
                z = g;
            } else {
                if (z == z->parent->right) {
                    z = z->parent;
                    root = left_rotate(root, z);
                }
                z->parent->color = BLACK;
                g->color = RED;
                root = right_rotate(root, g);
            }
        } else {
            struct rbtree *u = g->left;
            if (u && u->color == RED) {
                z->parent->color = BLACK;
                u->color = BLACK;
                g->color = RED;
                z = g;
            } else {
                if (z == z->parent->left) {
                    z = z->parent;
                    root = right_rotate(root, z);
                }
                z->parent->color = BLACK;
                g->color = RED;
                root = left_rotate(root, g);
            }
        }
    }
    root->color = BLACK;
    return root;
}

// добавление элемента
struct rbtree *rbtree_add(struct rbtree *root, int key) {
    struct rbtree *z = rbtree_new(key);
    if (!z) return root;
    struct rbtree *y = NULL;
    struct rbtree *x = root;
    while (x) {
        y = x;
        if (key < x->key) x = x->left;
        else if (key > x->key) x = x->right;
        else { free(z); return root; }
    }
    z->parent = y;
    if (!y) root = z;
    else if (key < y->key) y->left = z;
    else y->right = z;
    return rbtree_fixup(root, z);
}

// поиск по ключу
struct rbtree *rbtree_lookup(struct rbtree *root, int key) {
    struct rbtree *c = root;
    while (c) {
        if (key == c->key) return c;
        c = (key < c->key) ? c->left : c->right;
    }
    return NULL;
}

// поиск минимума
static struct rbtree *rbtree_min(struct rbtree *root) {
    if (!root) return NULL;
    struct rbtree *c = root;
    while (c->left) c = c->left;
    return c;
}

// трансплантация
static void transplant(struct rbtree **root, struct rbtree *u, struct rbtree *v) {
    if (!u->parent) *root = v;
    else if (u == u->parent->left) u->parent->left = v;
    else u->parent->right = v;
    if (v) v->parent = u->parent;
}

// восстановление свойств после удаления
static struct rbtree *delete_fixup(struct rbtree *root, struct rbtree *x, struct rbtree *xp) {
    while (x != root && (!x || x->color == BLACK)) {
        if (x == xp->left) {
            struct rbtree *w = xp->right;
            if (w && w->color == RED) {
                w->color = BLACK;
                xp->color = RED;
                root = left_rotate(root, xp);
                w = xp->right;
            }
            if ((!w->left || w->left->color == BLACK) &&
                (!w->right || w->right->color == BLACK)) {
                if (w) w->color = RED;
                x = xp;
                xp = x->parent;
            } else {
                if (!w->right || w->right->color == BLACK) {
                    if (w->left) w->left->color = BLACK;
                    w->color = RED;
                    root = right_rotate(root, w);
                    w = xp->right;
                }
                w->color = xp->color;
                xp->color = BLACK;
                if (w->right) w->right->color = BLACK;
                root = left_rotate(root, xp);
                x = root;
                xp = x->parent;
            }
        } else {
            struct rbtree *w = xp->left;
            if (w && w->color == RED) {
                w->color = BLACK;
                xp->color = RED;
                root = right_rotate(root, xp);
                w = xp->left;
            }
            if ((!w->right || w->right->color == BLACK) &&
                (!w->left || w->left->color == BLACK)) {
                if (w) w->color = RED;
                x = xp;
                xp = x->parent;
            } else {
                if (!w->left || w->left->color == BLACK) {
                    if (w->right) w->right->color = BLACK;
                    w->color = RED;
                    root = left_rotate(root, w);
                    w = xp->left;
                }
                w->color = xp->color;
                xp->color = BLACK;
                if (w->left) w->left->color = BLACK;
                root = right_rotate(root, xp);
                x = root;
                xp = x->parent;
            }
        }
    }
    if (x) x->color = BLACK;
    return root;
}

// удаление по ключу
struct rbtree *rbtree_delete(struct rbtree *root, int key) {
    struct rbtree *z = rbtree_lookup(root, key);
    if (!z) return root;
    struct rbtree *y = z;
    struct rbtree *x = NULL;
    struct rbtree *xp = NULL;
    int y_color = y->color;
    if (!z->left) {
        x = z->right;
        xp = z->parent;
        transplant(&root, z, z->right);
    } else if (!z->right) {
        x = z->left;
        xp = z->parent;
        transplant(&root, z, z->left);
    } else {
        y = rbtree_min(z->right);
        y_color = y->color;
        x = y->right;
        xp = y;
        if (y->parent == z) {
            if (x) x->parent = y;
        } else {
            transplant(&root, y, y->right);
            y->right = z->right;
            y->right->parent = y;
        }
        transplant(&root, z, y);
        y->left = z->left;
        y->left->parent = y;
        y->color = z->color;
    }
    free(z);
    if (y_color == BLACK) root = delete_fixup(root, x, xp);
    return root;
}

// освобождение памяти
void rbtree_free(struct rbtree *root) {
    if (!root) return;
    rbtree_free(root->left);
    rbtree_free(root->right);
    free(root);
}