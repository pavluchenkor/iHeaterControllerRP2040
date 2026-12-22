#pragma once
// Короткие имена источников и кодов ошибок для отправки журнала в link.
#include "error/error_defs.h" // ERRSRC_LIST, ERRCODE_LIST

// ---------- справочники из X-макросов ----------
static inline const char *errsrc_short_name(ErrSource s) {
  switch (s) {
#define GEN_SRC_CASE(enum_id, short_str)                                                                                                                                                               \
  case enum_id:                                                                                                                                                                                        \
    return short_str;
    ERRSRC_LIST(GEN_SRC_CASE)
#undef GEN_SRC_CASE
  default:
    return "?";
  }
}
static inline const char *errcode_machine_name(ErrCode c) {
  switch (c) {
#define GEN_CODE_CASE(enum_id, mach, human)                                                                                                                                                            \
  case enum_id:                                                                                                                                                                                        \
    return mach;
    ERRCODE_LIST(GEN_CODE_CASE)
#undef GEN_CODE_CASE
  default:
    return "ERR_UNKNOWN";
  }
}
static inline const char *errcode_human_text(ErrCode c) {
  switch (c) {
#define GEN_CODE_CASE(enum_id, mach, human)                                                                                                                                                            \
  case enum_id:                                                                                                                                                                                        \
    return human;
    ERRCODE_LIST(GEN_CODE_CASE)
#undef GEN_CODE_CASE
  default:
    return "";
  }
}
