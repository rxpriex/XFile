#include <rx_file.h>
#include <stdint.h>

struct rx_file {
  fstream stream;
  char *path;
  int err;
};

long get_file_size(rx_file *file) {
  if (file->stream == INVALID_FILE)
    return 0;
#ifdef _WIN32
  long x = GetFileSizeEx(file.stream, &x);
#else
  off_t current = lseek(file->stream, 0, SEEK_CUR);
  off_t size = lseek(file->stream, 0, SEEK_END);
  lseek(file->stream, current, SEEK_SET);
  return size;
#endif
}

rx_file *_open(char *path, int type) {
  rx_file *file = malloc(sizeof(rx_file));
  memset(file, 0, sizeof(rx_file));
#ifdef _WIN32
  int access = 0;
  if (type & READ_ONLY)
    access |= GENERIC_READ;
  else if (type & WRITE_ONLY)
    access |= GENERIC_WRITE;
  else
    access = GENERIC_READ | GENERIC_WRITE;
  int create = 0;
  if (type & CREATE_NEW)
    create = OPEN_ALWAYS;
  else if (type & CREATE_ONLY)
    create = CREATE_NEW;
  else
    create = OPEN_EXISTING;
  file.stream = CreateFile(path, access, 0, NULL, FILE_ATTRIBUTE_NORMAL, NULL);
#else
  int flag = 0;
  if (type & READ_ONLY)
    flag |= O_RDONLY;
  else if (type & WRITE_ONLY)
    flag |= O_WRONLY;
  else
    flag |= O_RDWR;
  if (type & CREATE_NEW || type & CREATE_ONLY) {
    flag |= O_CREAT;
    if (type & CREATE_ONLY)
      flag |= O_EXCL;
    file->stream = open(path, flag, RF_DEFAULT_MODE);
  } else
    file->stream = open(path, flag);
  if (file->stream == INVALID_FILE)
    file->err = errno;
#endif
  return file;
}

short _close(rx_file *file) {
  fstream stream = file->stream;
  free(file);
#ifdef _WIN32
  return CloseHandle(stream);
#else
  return close(stream);
#endif
}

void *_read(rx_file *file, long size, long *bytes_read) {

  uint8_t *_data = malloc(size + 1);
  memset(_data, 0, size);
  long _size_read = 0;
  while (_size_read < size) {
#ifdef _WIN32
    DWORD n;
    if (!ReadFile(file->stream, buffer + total, size - total, &n, NULL)) {
      return NULL;
    }
    if (n == 0)
      break;
    _size_read += n;
#else
    long n = read(file->stream, _data + _size_read, size - _size_read);
    if (n < 0) {
      if (errno == EINTR)
        continue;
      file->err = errno;
      return NULL;
    }
    if (n == 0) {
      break;
    }
    _size_read += n;
#endif
  }
  if (bytes_read)
    *bytes_read = _size_read;
  ((char *)_data)[_size_read] = '\0';
  _set_pointer(file, 0, START_OF_FILE);
  return _data;
}

short _write(rx_file *file, void *source, long offset, long size) {
  uint8_t *buffer = source;
  ssize_t _size_written = 0;
  if (offset == START_OF_FILE || offset == END_OF_FILE)
    _set_pointer(file, 0, offset);
  else
    _set_pointer(file, offset, 1);
#ifdef _WIN32

#else
  while (_size_written < size) {
    long ret =
        write(file->stream, buffer + _size_written, size - _size_written);
    if (ret < -1) {
      file->err = errno;
      return 0;
    }
    _size_written += ret;
  }
#endif
  _set_pointer(file, 0, START_OF_FILE);
  return 1;
}

uint8_t _exists(rx_file *file) { return file->stream != INVALID_FILE; }
ssize_t _get_size(rx_file *file) { return get_file_size(file); }
int _get_error(rx_file *file) { return file->err; }

short _set_pointer(rx_file *file, int offset, short pos) {
  short ret = 0;
#ifdef _WIN32
  LARGE_INTEGER o_pos;
  pos.QuadPart = offset;

  ret = SetFilePointerEx(file->stream, o_pos, NULL,
                         pos == END_OF_FILE     ? FILE_END
                         : pos == START_OF_FILE ? FILE_START
                                                : FILE_CURRENT);

  if (!ret) {
    file->err = erro;
    return 0;
  }
#else
  off_t result = lseek(file->stream, offset,
                       pos == END_OF_FILE     ? SEEK_END
                       : pos == START_OF_FILE ? SEEK_SET
                                              : SEEK_CUR);
  if (result == (off_t)-1) {
    file->err = errno;
    return 0;
  }
#endif
  return 1;
}

rx_file *_copy(rx_file *source_file, char *destination_path) {
  rx_file *cpy = _open(destination_path, CREATE_ONLY);
  if (cpy->err) {
    return cpy;
  }
  long bytes = 0;
  uint8_t *_data = _read(source_file, _get_size(source_file), &bytes);
  _write(cpy, _data, 0, bytes);
  return cpy;
}
