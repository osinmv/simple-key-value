#include "keyvalue.h"
#include "stdbool.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"

struct test {
    bool (*run_test)(void);
    char description[36];
};

bool test_insert()
{
    struct store* kv = store_init();
    int result = store_insert(kv, "super key", "super value");
    store_destroy(kv);
    return result == OK;
}

bool test_get()
{
    struct store* kv = store_init();
    store_insert(kv, "super key", "super value");
    struct container* result = store_get(kv, "super key");
    bool ret = result != NULL && strncmp("super value", result->data, strlen("super value") + 1) == 0;
    free_container(result);
    store_destroy(kv);
    return ret;
}

bool test_remove()
{
    struct store* kv = store_init();
    store_insert(kv, "super key", "super value");
    int result = store_remove(kv, "super key");
    store_destroy(kv);
    return result == OK;
}

bool test_remove_nonexistant()
{
    struct store* kv = store_init();
    store_insert(kv, "super key", "super value");
    int result = store_remove(kv, "meh key");
    store_destroy(kv);
    return result == DELETEERR;
}

bool test_destroy_empty_store()
{
    struct store* kv = store_init();
    return OK == store_destroy(kv);
}

bool test_resize()
{
    struct store* kv = store_init();
    char* keys[32] = { "key0",  "key1",  "key2",  "key3",  "key4",  "key5",  "key6",  "key7",
                       "key8",  "key9",  "key10", "key11", "key12", "key13", "key14", "key15",
                       "key16", "key17", "key18", "key19", "key20", "key21", "key22", "key23",
                       "key24", "key25", "key26", "key27", "key28", "key29", "key30", "key31" };
    for (int i = 0; i < 16; i++) {
        store_insert(kv, keys[i], keys[i]);
    }
    bool result = kv->store_size == 32;
    store_destroy(kv);
    return result;
}

bool test_insert_duplicate()
{
    struct store* kv = store_init();
    store_insert(kv, "key", "value1");
    int result = store_insert(kv, "key", "value2");
    struct container* got = store_get(kv, "key");
    bool ret = result == INSERTERR && got != NULL && strcmp(got->data, "value1") == 0 && kv->count == 1;
    free_container(got);
    store_destroy(kv);
    return ret;
}

bool test_get_nonexistent()
{
    struct store* kv = store_init();
    store_insert(kv, "key", "value");
    struct container* got = store_get(kv, "other");
    bool ret = got == NULL;
    free_container(got);
    store_destroy(kv);
    return ret;
}

bool test_get_after_remove()
{
    struct store* kv = store_init();
    store_insert(kv, "key", "value");
    store_remove(kv, "key");
    struct container* got = store_get(kv, "key");
    bool ret = got == NULL;
    free_container(got);
    store_destroy(kv);
    return ret;
}

bool test_reinsert_after_remove()
{
    struct store* kv = store_init();
    store_insert(kv, "key", "old");
    store_remove(kv, "key");
    int result = store_insert(kv, "key", "new");
    struct container* got = store_get(kv, "key");
    bool ret = result == OK && got != NULL && strcmp(got->data, "new") == 0;
    free_container(got);
    store_destroy(kv);
    return ret;
}

bool test_remove_keeps_others()
{
    struct store* kv = store_init();
    store_insert(kv, "a", "1");
    store_insert(kv, "b", "2");
    store_insert(kv, "c", "3");
    store_remove(kv, "b");
    struct container* a = store_get(kv, "a");
    struct container* b = store_get(kv, "b");
    struct container* c = store_get(kv, "c");
    bool ret = a != NULL && b == NULL && c != NULL
        && strcmp(a->data, "1") == 0 && strcmp(c->data, "3") == 0;
    free_container(a);
    free_container(b);
    free_container(c);
    store_destroy(kv);
    return ret;
}

bool test_count()
{
    struct store* kv = store_init();
    store_insert(kv, "a", "1");
    store_insert(kv, "b", "2");
    store_insert(kv, "a", "dup"); // fails, must not change count
    bool ok = kv->count == 2;
    store_remove(kv, "a");
    store_remove(kv, "missing"); // fails, must not change count
    ok = ok && kv->count == 1;
    store_destroy(kv);
    return ok;
}

bool test_get_size()
{
    struct store* kv = store_init();
    store_insert(kv, "key", "hello");
    struct container* got = store_get(kv, "key");
    bool ret = got != NULL && got->size == (int)strlen("hello") + 1;
    free_container(got);
    store_destroy(kv);
    return ret;
}

bool test_get_returns_copy()
{
    struct store* kv = store_init();
    store_insert(kv, "key", "value");
    struct container* first = store_get(kv, "key");
    ((char*)first->data)[0] = 'X';
    struct container* second = store_get(kv, "key");
    bool ret = second != NULL && strcmp(second->data, "value") == 0;
    free_container(first);
    free_container(second);
    store_destroy(kv);
    return ret;
}

bool test_insert_copies_input()
{
    struct store* kv = store_init();
    char value[] = "original";
    store_insert(kv, "key", value);
    value[0] = 'X';
    struct container* got = store_get(kv, "key");
    bool ret = got != NULL && strcmp(got->data, "original") == 0;
    free_container(got);
    store_destroy(kv);
    return ret;
}

bool test_empty_key_and_value()
{
    struct store* kv = store_init();
    int result = store_insert(kv, "", "");
    struct container* got = store_get(kv, "");
    bool ret = result == OK && got != NULL && got->size == 1 && ((char*)got->data)[0] == '\0';
    free_container(got);
    store_destroy(kv);
    return ret;
}

bool test_key_too_long()
{
    struct store* kv = store_init();
    char key[MAX_STR_LEN + 36];
    memset(key, 'a', sizeof(key));
    key[sizeof(key) - 1] = '\0';
    int result = store_insert(kv, key, "value");
    struct container* got = store_get(kv, key);
    bool ret = result == INSERTERR && got == NULL && kv->count == 0;
    free_container(got);
    store_destroy(kv);
    return ret;
}

bool test_resize_boundary()
{
    struct store* kv = store_init();
    char key[16];
    for (int i = 0; i < 12; i++) {
        snprintf(key, sizeof(key), "key%d", i);
        store_insert(kv, key, key);
    }
    bool ok = kv->store_size == DEFAULT_SIZE;
    store_insert(kv, "key12", "key12"); // 13th insert crosses 70% load
    ok = ok && kv->store_size == DEFAULT_SIZE * 2;
    store_destroy(kv);
    return ok;
}

bool test_many_inserts_and_removes()
{
    struct store* kv = store_init();
    char key[32], value[32];
    bool ok = true;
    for (int i = 0; i < 1000; i++) {
        snprintf(key, sizeof(key), "key%d", i);
        snprintf(value, sizeof(value), "value%d", i);
        ok = ok && store_insert(kv, key, value) == OK;
    }
    ok = ok && kv->count == 1000;
    for (int i = 0; i < 1000; i += 2) {
        snprintf(key, sizeof(key), "key%d", i);
        ok = ok && store_remove(kv, key) == OK;
    }
    ok = ok && kv->count == 500;
    for (int i = 0; i < 1000; i++) {
        snprintf(key, sizeof(key), "key%d", i);
        snprintf(value, sizeof(value), "value%d", i);
        struct container* got = store_get(kv, key);
        if (i % 2 == 0) {
            ok = ok && got == NULL;
        } else {
            ok = ok && got != NULL && strcmp(got->data, value) == 0;
        }
        free_container(got);
    }
    store_destroy(kv);
    return ok;
}

int main()
{
    struct test tests[] = { { test_insert, "insert test" },
                            { test_get, "get test" },
                            { test_remove, "remove test" },
                            { test_destroy_empty_store, "destroy empty store test" },
                            { test_remove_nonexistant, "remove nonexistant test" },
                            { test_resize, "resize test" },
                            { test_insert_duplicate, "insert duplicate test" },
                            { test_get_nonexistent, "get nonexistent test" },
                            { test_get_after_remove, "get after remove test" },
                            { test_reinsert_after_remove, "reinsert after remove test" },
                            { test_remove_keeps_others, "remove keeps others test" },
                            { test_count, "count test" },
                            { test_get_size, "get size test" },
                            { test_get_returns_copy, "get returns copy test" },
                            { test_insert_copies_input, "insert copies input test" },
                            { test_empty_key_and_value, "empty key and value test" },
                            { test_key_too_long, "key too long test" },
                            { test_resize_boundary, "resize boundary test" },
                            { test_many_inserts_and_removes, "many inserts and removes test" } };
    int result = 0;
    for (int i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        bool test_succeed = tests[i].run_test();
        if (test_succeed) {
            fprintf(stdout, "TEST SUCCESS: %s\n", tests[i].description);
        } else {
            fprintf(stderr, "TEST FAIL: %s\n", tests[i].description);
            result = 255;
        }
    }
    return result;
}
