#include "utils.h"

char* readFile(const char* path) {
  FILE* file = fopen(path, "rb");

  if (!file)
    LOG_ERRORf("Failed to open file: [%s]", path);

  // Check length
  fseek(file, 0, SEEK_END);
  long length = ftell(file);
  if (length < 0) {
    LOG_WARNINGf("Nothing to read from file: [%s]", path);
    fclose(file);
    return NULL;
  }

  // Back to the beginning of the file
  fseek(file, 0, SEEK_SET);

  char* buf = (char*)malloc(length + 1); // +1 for the null terminator '\0'
  if (!buf)
    LOG_ERRORf("Memory allocation failed for file: [%s]", path);

  size_t bytesRead = fread(buf, 1, length, file);
  buf[bytesRead] = '\0';

  fclose(file);

  return buf;
}

