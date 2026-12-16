#include "utils.h"

typedef const char* cstr;

char* readFile(cstr path) {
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

cstr getFileName(cstr path) {
  cstr slash = strrchr(path, '/');

#ifdef _WIN32
  str backslash = strrchr(path, '/');
  if (backslash && (!slash || backslash > slash))
    slash = backslash;
#endif /* ifdef _WIN32 */

  return slash ? slash + 1 : path;
}

void writeFile(cstr path, const void* data, size_t elementSize, size_t elementCount) {
  FILE* file = fopen(path, "wb");
  if (!file)
    LOG_ERRORf("Failed to open file: [%s]", path);

  size_t written = fwrite(data, elementSize, elementCount, file);
  if (written != elementCount)
    LOG_ERRORf("Failed to write all elemnts to [%s], element size: [%zu], count: [%zu]", path, elementSize, elementCount);

  fclose(file);
}

