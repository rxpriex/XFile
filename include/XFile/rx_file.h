/**
 * @file rx_file.h
 * @brief Definition file for rx_file
 * */

#ifndef RX_FILE_HEADER
#define RX_FILE_HEADER

#include <stdint.h>
#ifdef _WIN32
#include <windows.h>
typedef HANDLE fstream;
#define errno GetLastError()

/**
 * @brief Represents the value of the file-exists error on the specific
 * platform */
#define XF_FILE_EXISTS ERROR_FILE_EXISTS
/**
 * @brief Represents the value of the file-not-found error on the specific
 * platform */
#define XF_FILE_NOT_FOUND ERROR_FILE_NOT_FOUND
/**
 * @brief Represents the value of the is_directory error on the specific
 * platform */
#define XF_IS_DIRECTORY ERROR_ACCESS_DENIED
/**
 * @brief Represents the value of a invalid fstream on the specific plattform
 */
#define INVALID_FILE -1

#else
typedef int fstream;
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

/** @brief Represents the value of the file-exists error on the specific
 * platform */
#define XF_FILE_EXISTS EEXIST
/** @brief Represents the value of the file-not-found error on the specific
 * platform */
#define XF_FILE_NOT_FOUND ENOENT
/** @brief Represents the value of the is_directory error on the specific
 * platform */
#define XF_IS_DIRECTORY EISDIR

/** @brief Represents the value of a invalid fstream on the specific platform
 */
#define INVALID_FILE -1

#endif

/** @brief Represents the offset -1 for the write call(Append to end of file) */
#define END_OF_FILE -1
/** @brief Represents the offset 0 for the write call(Insert front) */
#define START_OF_FILE 0

/** @brief defines default permissions for new files */
#define RF_DEFAULT_MODE 0644
/** @brief defines default permissions for new directories */
#define RF_DEFAULT_MODE_DIRECTORY 0755

/**
 * @brief Path is valid but doesnt support write or read actions.
 * */
#define UNWRITEABLE -2

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @defgroup RX_FILE File utilities
 * @brief Structs and functions for file management.
 * @{
 */

/**
 * @brief enum to define file behaviour
 * */
typedef enum {
  READ_ONLY =
      1 << 0, /**< Sets O_READONLY flags on linux and GENERIC_READ on Windows */
  WRITE_ONLY =
      1
      << 1, /**< Sets O_WRITEONLY flags on linux and GENERIC_WRITE on Windows */
  CREATE_NEW = 1 << 2,  /**< Create a new file if path doesnt exist */
  CREATE_ONLY = 1 << 3, /**< Create a new file and fail if it already exists */
  SHARED_ACCESS =
      1 << 4, /**< Enabled shared access for file(disabled by default) */
  TREAT_AS_DIRECTORY = 1 << 5, /**< If a path is opened with this flag it will
                         be treated as a directory */
  FILE_DATA = 1 << 6,          /**< fetch metadata for file */
  FILE_STREAM = 1 << 7,        /**< open a file stream*/
  RESOLVE_ABSOLUTE_PATH =
      1 << 8, /** resolve the file path to the absolute path */
} file_open_flags;

typedef enum {
  EXACT_MATCH = 1 << 0,
  SEARCH_CONTENTS = 1 << 1,
  RETURN_ON_FIRST_MATCH = 1 << 2,
} search_flags;

typedef enum {
  RECURSIVE = 1 << 0,
} iteration_flags;

typedef enum { REG_FILE, DIRECTORY, SYMLINK, UNKNOWN } file_types;

/**
 * @brief A struct representing a file on the harddrive
 */
typedef struct rx_file rx_file;

/**
 * @brief a struct to provide file info.
 */
typedef struct {
  uint8_t file_type;
  uint8_t exists;
  char *last_mod;
  unsigned long device_id;
  unsigned long file_id;
  unsigned long file_size;
  int err;
} file_info;

/**
 * @brief Open a file with all content flags.
 * @param type Flags for opening the file(defined in fstream_type)
 */
rx_file *_open(char *path, int flags);

/**
 * @brief Create a file and choose its contents via flags.
 */
rx_file *_custom_open(char *path, int flags);

/**
 * @brief Closes the file handle/fd
 * @details
 * Will free the memory allocated to the rx_file object but not the memory for
 * the path(if manually allocated). Wont fail when closing incomplete or
 * temporary rx_file structs.
 */
short _close(rx_file *file);

/**
 * @brief a getter for the file info struct.
 */
file_info *_get_file_data(rx_file *file);
/**
 * @brief Manually refetch file data for a rx_file struct.
 * @details Wont attempt to perform file operations or open a stream. Can be
 * used on temporary or incomplete files. Wont crash on invalid path or rx_file
 * pointer.
 * */
short _set_file_info(rx_file *file);

/**
 * @brief Attempt to read size number of bytes from the File
 * @details Will retry on partial read without error or with an interrupt
 * @param bytes_read A pointer to a long where the total amount of bytes read is
 * saved. Can be NULL. Can be smaller than size.
 */
void *_read(rx_file *file, long size, long *bytes_read);
/**
 * @brief Write size bytes into a file at offset
 * @details
 * Behaves like read and will retry partial writes
 */
short _write(rx_file *file, void *source, long offset, long size);
/**
 * Check if a opened file is valid
 */
uint8_t _exists(rx_file *file);

/**
 * @brief attemps to fill a file_info struct with information about the path
 * provided.
 */
file_info _get_file_info(char *path);

/**
 * @brief Get the last error saved in the file.
 */
int _get_error(rx_file *file);

/**
 * @brief Return a pointer to the file path(relative from where the application
 * was run).
 */
char *_get_path(rx_file *file);

rx_file *_get_next(rx_file *file);

/**
 * @brief Set the file pointer.
 * @param offset Value by which the file pointer should be moved.
 * @param pos Starting value(defined by macro).
 * */
short _set_pointer(rx_file *file, int offset, short pos);

/**
 * @brief Copy the source file into the target directory.
 * @param destination_path Complete path the copy should have, including file
 * name and extension.
 * @param flags additional flags like RECURSIVE
 * @details Will fail with ERROR_FILE_EXISTS(error field rx_file) if the target
 *file already exists.
 */
rx_file *_copy(rx_file *source_file, char *destination_path, int flags);

rx_file *_list_dir(rx_file *file);

rx_file *_find(char *filename, rx_file *root, int flags,
               void (*match)(rx_file *));

void _iterate(rx_file *file, uint8_t (*file_handle)(rx_file *, void *param),
              int flags, void *param);

#endif

/** @} */
