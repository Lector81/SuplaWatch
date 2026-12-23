#pragma once
#ifdef __cplusplus
extern "C" {
#endif
void *helix_malloc(int size);   // zdefiniowane w mp3_decode.cpp
void helix_free(void *ptr);
#ifdef __cplusplus
}
#endif
