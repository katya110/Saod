#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#if defined(_MSC_VER)
#include <intrin.h>
#endif

#include "rbtree.h"
#include "sgtree.h"

static inline uint64_t get_ticks(void) {
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
    return __rdtsc();
#elif defined(__x86_64__) || defined(__i386__)
    uint32_t lo, hi;
    __asm__ volatile("rdtsc" : "=a" (lo), "=d" (hi));
    return ((uint64_t)hi << 32) | lo;
#elif defined(__aarch64__)
    uint64_t val;
    __asm__ volatile("mrs %0, cntvct_el0" : "=r" (val));
    return val;
#else
#error "Unsupported CPU architecture for tick counter"
#endif
}

static inline void sleep_ms(long ms) {
#ifdef _WIN32
    Sleep((DWORD)ms);
#else
    struct timespec ts = {0, ms * 1000000L};
    nanosleep(&ts, NULL);
#endif
}

static uint64_t calibrate_cpu_frequency(void) {
    uint64_t start_ticks = get_ticks();
    sleep_ms(100);
    uint64_t end_ticks = get_ticks();
    return (end_ticks - start_ticks) * 10;
}

static void bench_insert(int n, uint64_t freq,
                         double *rbt_rand_ms, double *sg_rand_ms,
                         double *rbt_sort_ms, double *sg_sort_ms) {
    int *keys = (int *)malloc((size_t)n * sizeof(int));
    for (int i = 0; i < n; i++) {
        keys[i] = rand();
    }

    struct rbtree *rbt = NULL;
    uint64_t t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        rbt = rbtree_add(rbt, keys[i]);
    }
    uint64_t t1 = get_ticks();
    *rbt_rand_ms = (double)(t1 - t0) * 1000.0 / (double)freq;
    rbtree_free(rbt);

    struct sg_tree *sg = sgtree_create_alpha(0.67);
    t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        sgtree_insert(sg, keys[i]);
    }
    t1 = get_ticks();
    *sg_rand_ms = (double)(t1 - t0) * 1000.0 / (double)freq;
    sgtree_free(sg);

    rbt = NULL;
    t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        rbt = rbtree_add(rbt, i);
    }
    t1 = get_ticks();
    *rbt_sort_ms = (double)(t1 - t0) * 1000.0 / (double)freq;
    rbtree_free(rbt);

    sg = sgtree_create_alpha(0.67);
    t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        sgtree_insert(sg, i);
    }
    t1 = get_ticks();
    *sg_sort_ms = (double)(t1 - t0) * 1000.0 / (double)freq;
    sgtree_free(sg);

    free(keys);
}

static void bench_search(int n, uint64_t freq,
                         double *rbt_avg_ms, double *sg_avg_ms,
                         double *rbt_worst_ms, double *sg_worst_ms) {
    volatile uintptr_t sink = 0;

    int *keys = (int *)malloc((size_t)n * sizeof(int));
    int *search_rand = (int *)malloc((size_t)n * sizeof(int));
    int *search_sort = (int *)malloc((size_t)n * sizeof(int));
    for (int i = 0; i < n; i++) {
        keys[i] = rand();
        search_rand[i] = rand();
        search_sort[i] = rand() % n;
    }

    struct rbtree *rbt = NULL;
    struct sg_tree *sg = sgtree_create_alpha(0.67);
    for (int i = 0; i < n; i++) {
        rbt = rbtree_add(rbt, keys[i]);
        sgtree_insert(sg, keys[i]);
    }

    uint64_t t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        sink ^= (uintptr_t)rbtree_lookup(rbt, search_rand[i]);
    }
    uint64_t t1 = get_ticks();
    *rbt_avg_ms = (double)(t1 - t0) * 1000.0 / (double)freq;

    t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        sink ^= (uintptr_t)sgtree_lookup(sg, search_rand[i]);
    }
    t1 = get_ticks();
    *sg_avg_ms = (double)(t1 - t0) * 1000.0 / (double)freq;

    rbtree_free(rbt);
    sgtree_free(sg);

    rbt = NULL;
    sg = sgtree_create_alpha(0.67);
    for (int i = 0; i < n; i++) {
        rbt = rbtree_add(rbt, i);
        sgtree_insert(sg, i);
    }

    t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        sink ^= (uintptr_t)rbtree_lookup(rbt, search_sort[i]);
    }
    t1 = get_ticks();
    *rbt_worst_ms = (double)(t1 - t0) * 1000.0 / (double)freq;

    t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        sink ^= (uintptr_t)sgtree_lookup(sg, search_sort[i]);
    }
    t1 = get_ticks();
    *sg_worst_ms = (double)(t1 - t0) * 1000.0 / (double)freq;

    rbtree_free(rbt);
    sgtree_free(sg);

    free(keys);
    free(search_rand);
    free(search_sort);
    (void)sink;
}

static void bench_alpha_case(int n, double alpha, int sorted,
                             const int *keys, const int *queries,
                             uint64_t freq,
                             double *ins_ms, double *srch_ms, double *del_ms, int *height) {
    volatile uintptr_t sink = 0;
    struct sg_tree *sg = sgtree_create_alpha(alpha);

    uint64_t t0 = get_ticks();
    if (sorted) {
        for (int i = 0; i < n; i++) {
            sgtree_insert(sg, i);
        }
    } else {
        for (int i = 0; i < n; i++) {
            sgtree_insert(sg, keys[i]);
        }
    }
    uint64_t t1 = get_ticks();
    *ins_ms = (double)(t1 - t0) * 1000.0 / (double)freq;

    *height = sgtree_height(sg);

    t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        sink ^= (uintptr_t)sgtree_lookup(sg, queries[i]);
    }
    t1 = get_ticks();
    *srch_ms = (double)(t1 - t0) * 1000.0 / (double)freq;

    t0 = get_ticks();
    for (int i = 0; i < n; i++) {
        sgtree_delete(sg, queries[i]);
    }
    t1 = get_ticks();
    *del_ms = (double)(t1 - t0) * 1000.0 / (double)freq;

    sgtree_free(sg);
    (void)sink;
}

int main(void) {
    srand(42);
    uint64_t freq = calibrate_cpu_frequency();

    printf("Timer frequency: %llu Hz\n\n", (unsigned long long)freq);

    printf("Таблица 1. Время вставки элемента (мс)\n");
    printf("| %8s | %13s | %13s | %13s | %13s |\n",
           "n", "RBT rand", "SG rand", "RBT sort", "SG sort");

    for (int n = 20000; n <= 200000; n += 20000) {
        double rbt_rand, sg_rand, rbt_sort, sg_sort;
        bench_insert(n, freq, &rbt_rand, &sg_rand, &rbt_sort, &sg_sort);
        printf("| %8d | %13.3f | %13.3f | %13.3f | %13.3f |\n",
               n, rbt_rand, sg_rand, rbt_sort, sg_sort);
        fflush(stdout);
    }

    printf("\nТаблица 2. Время поиска элемента (мс)\n");
    printf("| %8s | %13s | %13s | %13s | %13s |\n",
           "n", "RBT avg", "SG avg", "RBT worst", "SG worst");

    for (int n = 20000; n <= 200000; n += 20000) {
        double rbt_avg, sg_avg, rbt_worst, sg_worst;
        bench_search(n, freq, &rbt_avg, &sg_avg, &rbt_worst, &sg_worst);
        printf("| %8d | %13.3f | %13.3f | %13.3f | %13.3f |\n",
               n, rbt_avg, sg_avg, rbt_worst, sg_worst);
        fflush(stdout);
    }

    const double alphas[3] = {0.5, 0.67, 1.0};

    printf("\nТаблица 3а. Scapegoat, случайные ключи (мс)\n");
    printf("| %8s | %10s | %10s | %10s | %10s | %10s | %10s | %10s | %10s | %10s | %6s | %6s | %6s |\n",
           "n",
           "вст 0.5", "вст 0.67", "вст 1.0",
           "поиск 0.5", "поиск 0.67", "поиск 1.0",
           "удал 0.5", "удал 0.67", "удал 1.0",
           "h(0.5)", "h(0.67)", "h(1.0)");

    for (int n = 20000; n <= 200000; n += 20000) {
        int *keys = (int *)malloc((size_t)n * sizeof(int));
        int *queries = (int *)malloc((size_t)n * sizeof(int));
        for (int i = 0; i < n; i++) {
            keys[i] = rand();
            queries[i] = keys[rand() % (i + 1)];
        }

        double ins[3], srch[3], del[3];
        int h[3];
        for (int a = 0; a < 3; a++) {
            bench_alpha_case(n, alphas[a], 0, keys, queries, freq, &ins[a], &srch[a], &del[a], &h[a]);
        }

        printf("| %8d | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %6d | %6d | %6d |\n",
               n, ins[0], ins[1], ins[2], srch[0], srch[1], srch[2], del[0], del[1], del[2], h[0], h[1], h[2]);
        fflush(stdout);

        free(keys);
        free(queries);
    }

    printf("\nТаблица 3б. Scapegoat, отсортированные ключи (мс)\n");
    printf("| %8s | %10s | %10s | %10s | %10s | %10s | %10s | %10s | %10s | %10s | %6s | %6s | %6s |\n",
           "n",
           "вст 0.5", "вст 0.67", "вст 1.0",
           "поиск 0.5", "поиск 0.67", "поиск 1.0",
           "удал 0.5", "удал 0.67", "удал 1.0",
           "h(0.5)", "h(0.67)", "h(1.0)");

    for (int n = 2000; n <= 20000; n += 2000) {
        int *queries = (int *)malloc((size_t)n * sizeof(int));
        for (int i = 0; i < n; i++) {
            queries[i] = rand() % n;
        }

        double ins[3], srch[3], del[3];
        int h[3];
        for (int a = 0; a < 3; a++) {
            bench_alpha_case(n, alphas[a], 1, NULL, queries, freq, &ins[a], &srch[a], &del[a], &h[a]);
        }

        printf("| %8d | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %10.3f | %6d | %6d | %6d |\n",
               n, ins[0], ins[1], ins[2], srch[0], srch[1], srch[2], del[0], del[1], del[2], h[0], h[1], h[2]);
        fflush(stdout);

        free(queries);
    }


    return 0;
}