#include "banks.h"
#define MYBANK BANK(4)

#include "globals.h"
#include "variables.h"
#include "dictionary.h"
#include "terminal.h"
#include "strutil.h"
#include "string.h"

void to_upper(char* name) {
  // changes to upper case in place
  int limit = bk_strlen(name);
  for (int i=0; i<limit; i++) {
    char c = name[i];
    if (c >= 'a' && c <= 'z') {
      name[i] = c - ('a' - 'A');
    }
  }
}

int var_set(const char* name, const char* value) {
  if (name == 0) {
    return VAR_ERR_INVALID_NAME;
  }

  if (bk_strlen(name) > MAX_VAR_NAME) {
    return VAR_ERR_NAME_TOO_LONG;
  }

  char key[MAX_VAR_NAME + 1];
  bk_strcpy(key, name);
  to_upper(key);

  if (value == 0 || value[0] == 0) {
    dict_remove(&system_dict, DE_TYPE_VAR, key);
    return VAR_OK;
  }

  if (bk_strlen(value) > MAX_VAR_VAL) {
    return VAR_ERR_VALUE_TOO_LONG;
  }

  if (!dict_put(&system_dict, DE_TYPE_VAR, key, value)) {
    return VAR_ERR_ENV_FULL;
  }

  return VAR_OK;
}

void initSystemVars() {
  char zero_status[2];
  zero_status[0] = '0';
  zero_status[1] = 0;
  bk_vars_set(str2ram("STATUS"), zero_status);

  if (currentDsr != 0 && currentDsr->name[0] != 0) {
    char configroot[16];
    bk_strcpy(configroot, currentDsr->name);
    bk_strcat(configroot, str2ram(".CONFIG."));
    bk_vars_set(str2ram("CONFIGROOT"), configroot);
  }
}

int var_get(const char* name, char* buf, int limit) {
  if (buf == 0 || limit <= 0) {
    return 0;
  }
  buf[0] = 0;

  if (name == 0 || bk_strlen(name) > MAX_VAR_NAME) {
    return 0;
  }

  char key[MAX_VAR_NAME + 1];
  bk_strcpy(key, name);
  to_upper(key);

  const char* val = dict_get(&system_dict, DE_TYPE_VAR, key);
  if (val == 0) {
    return 0;
  }

  int i = 0;
  while (val[i] != 0 && i < limit - 1) {
    buf[i] = val[i];
    i++;
  }
  buf[i] = 0;
  return 1;
}

int onVarEntry(struct DictEntry* entry) {
  if (entry->type == DE_TYPE_VAR && request_break == 0) {
    bk_tputs_ram(entry->data);
    bk_tputc('=');
    bk_tputs_ram(entry->data + entry->keylen + 1);
    bk_tputc('\n');
  }
  return 0;
}

void printVars() {
  dict_visit(&system_dict, onVarEntry);
  bk_tputc('\n');
}
