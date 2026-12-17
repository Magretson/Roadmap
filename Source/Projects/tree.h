#pragma once
#include "../native.h"
#define MAX_ITEMS 4096
typedef struct {
    wchar_t name[260];
    int parent,first,next,folder,expanded;
} Entry;
extern Entry items[MAX_ITEMS+1];
extern int item_count;
int tree_open(LPCWSTR world);
LPCWSTR tree_add(int parent,LPCWSTR name,int folder,int *result);
LPCWSTR tree_move(int id,int parent,int before);
int item_relative(int id,wchar_t *out);
