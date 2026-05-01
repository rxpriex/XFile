#include <XFile/rx_file.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

struct rx_file {
  fstream stream;       // The file stream used for read and write operations
  file_info data;       // File metadata(can be left empty)
  struct rx_file *next; // A pointer to another object for linked lists
  char *path;
  int name_offset;
  int ending_offset;
  int err;
};

char *comb_path(char *path, char *file) {
  int path_size = strlen(path);
  int file_size = strlen(file);
  char *result = malloc(path_size + file_size + 2);
  memcpy(result, path, path_size);
  result[path_size] = '/'; // TODO windows might require '\'?
  memcpy(result + (path_size + 1), file, file_size);
  result[path_size + file_size + 1] = '\0';
  return result;
}

char *get_absolute_path(char *path) {
#ifdef _WIN32
//
#else
  return realpath(path, NULL);
#endif
}

int _mkdir(rx_file *file, int flags) {
#ifdef _WIN32
//
#else

#endif
}

rx_file *_custom_open(char *path, int flags) {
  rx_file *file = malloc(sizeof(rx_file));
  memset(file, 0, sizeof(rx_file));
  if (flags & RESOLVE_ABSOLUTE_PATH) {
    char *absl_path = get_absolute_path(path);
    if (absl_path) {
      file->path = absl_path;
    } else {
      file->stream = INVALID_FILE;
      file->err = errno;
      return file;
    }
  }
  if (flags & FILE_DATA) {
    file->data = _get_file_info(path);
    if (file->data.file_type == DIRECTORY) {
      file->stream = UNWRITEABLE;
      return file;
    }

    if (!file->data.exists)
      if ((!(flags & CREATE_ONLY) && !(flags & CREATE_NEW)) ||
          file->err != XF_FILE_NOT_FOUND) {
        file->stream = INVALID_FILE;
        return file;
      }
  }
  if (flags & TREAT_AS_DIRECTORY) {
    _mkdir(file, flags);
    return file;
  }
  if (flags & FILE_STREAM) {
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
    file.stream =
        CreateFile(path, access, 0, NULL, FILE_ATTRIBUTE_NORMAL, NULL);
#else
    int flag = 0;
    if (flags & READ_ONLY)
      flag |= O_RDONLY;
    else if (flags & WRITE_ONLY)
      flag |= O_WRONLY;
    else
      flag |= O_RDWR;
    if (flags & CREATE_NEW || flags & CREATE_ONLY) {
      flag |= O_CREAT;
      if (flags & CREATE_ONLY)
        flag |= O_EXCL;
      file->stream = open(path, flag, RF_DEFAULT_MODE);
    } else
      file->stream = open(path, flag);
    if (file->stream == INVALID_FILE)
      file->err = errno;
#endif
  } else {
    file->stream = UNWRITEABLE;
  }
  return file;
}

rx_file *_open(char *path, int flags) {
  return _custom_open(path,
                      flags | FILE_STREAM | FILE_DATA | RESOLVE_ABSOLUTE_PATH);
}

short _close(rx_file *file) {
  fstream stream;
  if (file) {
    stream = file->stream;
    if (file->path) {
      free(file->path);
    }
    if (file->data.last_mod) {
      free(file->data.last_mod);
    }
    free(file);
  } else {
    return 0;
  }
#ifdef _WIN32
  return CloseHandle(stream);
#else
  return close(stream);
#endif
}

short _set_file_info(rx_file *file) {
  file_info inf = _get_file_info(file->path);
  if (inf.exists) {
    file->data = inf;
    return 1;
  } else {
    file->err = errno;
    return 0;
  }
}

void *_read(rx_file *file, long size, long *bytes_read) {
  if (file->stream == INVALID_FILE || file->stream == UNWRITEABLE)
    return NULL;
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
  if (file->stream == INVALID_FILE || file->stream == UNWRITEABLE)
    return 0;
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
file_info _get_file_info(char *path) {
  file_info info = {0};
#ifdef _WIN32
//
#else
  struct stat stats;
  if (lstat(path, &stats)) {
    info.exists = 0;
    return info;
  }
  info.file_type = S_ISREG(stats.st_mode)   ? REG_FILE
                   : S_ISDIR(stats.st_mode) ? DIRECTORY
                   : S_ISLNK(stats.st_mode) ? SYMLINK
                                            : UNKNOWN;
  info.device_id = stats.st_dev;
  info.file_id = stats.st_ino;
  info.file_size = stats.st_size;
  char *atime_str = malloc(sizeof(char) * 64);
  strftime(atime_str, sizeof(atime_str), "%Y-%m-%d %H:%M:%S",
           localtime(&stats.st_mtim.tv_sec));
  info.last_mod = atime_str;
  info.exists = 1;
#endif
  return info;
}

file_info *_get_file_data(rx_file *file) { return &(file->data); }

char *_get_path(rx_file *file) { return file->path; }
int _get_error(rx_file *file) { return file->err; }
rx_file *_get_next(rx_file *file) { return file->next; }

short _set_pointer(rx_file *file, int offset, short pos) {
  if (file->stream == INVALID_FILE || file->stream == UNWRITEABLE)
    return 0;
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

rx_file *_list_dir(rx_file *file) {
  rx_file *result = NULL;
  rx_file *head = NULL;
  if (file->data.file_type != DIRECTORY || !(file->data.exists))
    return NULL;
  rx_file *directories = file;
#ifdef _WIN32
//
#else
  DIR *dp;
  struct dirent *ep;
  dp = opendir(directories->path);
  if (dp != NULL) {
    while ((ep = readdir(dp)) != NULL) {
      if ((ep->d_name[0] == '.' && ep->d_name[1] == '\0') ||
          (ep->d_name[0] == '.' && ep->d_name[1] == '.' &&
           ep->d_name[2] == '\0'))
        continue;
      char *path = comb_path(file->path, ep->d_name);
      int name_offset = strlen(file->path) + 1;
      rx_file *entry = _custom_open(path, RESOLVE_ABSOLUTE_PATH | FILE_DATA);
      entry->name_offset = name_offset;
      if (result) {
        head->next = entry;
        head = entry;
      } else {
        result = entry;
        head = entry;
      }
    }

    (void)closedir(dp);
  }
#endif

  return result;
}

struct search_res {
  char *needle;
  int flags;
  rx_file *result;
  rx_file *result_tail;
  void (*on_match)(rx_file *);
};

uint8_t _check_file(rx_file *file, void *param) {
  struct search_res *sr = (struct search_res *)param;
  if (!strcmp(sr->needle, file->path + file->name_offset)) {
    if (sr->on_match) {
      sr->on_match(file);
    }
    if (sr->flags & RETURN_ON_FIRST_MATCH) {
      sr->result = _open(file->path, 0);
      return 0;
    } else {
      if (sr->result) {
        sr->result_tail->next = _open(file->path, 0);
        sr->result_tail = sr->result_tail->next;
      } else {
        sr->result = _open(file->path, 0);
        sr->result_tail = sr->result;
      }
      return 1;
    }
  } else
    return 1;
}

rx_file *_find(char *name, rx_file *root, int search_flags,
               void (*match)(rx_file *)) {
  struct search_res sr = {0};
  sr.needle = name;
  sr.flags = search_flags;
  sr.on_match = match;

  _iterate(root, _check_file, RECURSIVE, &sr);
  return sr.result;
}

void _iterate(rx_file *root_file,
              uint8_t (*_file_handler)(rx_file *, void *param), int flags,
              void *param) {
  rx_file *directories = root_file;
  rx_file *directory_tail = directories;
  rx_file *next = NULL;
  if (directories->data.file_type != DIRECTORY)
    return;
  while (directories) {
    rx_file *file = _list_dir(directories);
    while (file && !file->err) {
      if (!_file_handler(file, param)) {
        while (file) {
          next = file->next;
          _close(file);
          file = next;
        }
        while (directories) {
          next = directories->next;
          _close(directories);
          directories = next;
        }
        return;
      }
      next = file->next;
      if (file->data.file_type == DIRECTORY && flags & RECURSIVE) {
        if (directories) {
          directory_tail->next = file;
          directory_tail = file;
          directory_tail->next = NULL;
        } else {
          directories = file;
          directory_tail = file;
        }
      } else {
        _close(file);
      }
      file = next;
    }
    next = directories->next;
    _close(directories);
    directories = next;
  }
}

rx_file *_copy(rx_file *source_file, char *destination_path, int flags) {
  rx_file *cpy = _open(destination_path, CREATE_ONLY);
  if (cpy->err) {
    return cpy;
  }
  long bytes = 0;
  uint8_t *_data =
      _read(source_file, _get_file_data(source_file)->file_size, &bytes);
  _write(cpy, _data, 0, bytes);
  return cpy;
}
