#pragma once
#define WORLD_NAME_LIMIT 100
const wchar_t *create_world(const wchar_t *base, const wchar_t *name);
int list_worlds(const wchar_t *base, int (*add)(const wchar_t *name));
const wchar_t *validate_item(const wchar_t *name);
int delete_world(const wchar_t *base,const wchar_t *name,const wchar_t *typed);
