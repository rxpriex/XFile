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

/** @brief Represents the value of the file-exists error on the specific
 * plattform */
#define ERROR_FILE_EXISTS ERROR_ALREADY_EXISTS
/** @brief Represents the value of a invalid fstream on the specific plattform
 */
#define INVALID_FILE -1

#else
typedef int fstream;
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

/** @brief Represents the value of the file-exists error on the specific
 * plattform */
#define ERROR_FILE_EXISTS EEXIST
/** @brief Represents the value of a invalid fstream on the specific plattform
 */
#define INVALID_FILE -1

#endif

/** @brief Represents the offset -1 for the write call(Append to end of file) */
#define END_OF_FILE -1
/** @brief Represents the offset 0 for the write call(Insert front) */
#define START_OF_FILE 0

/** @brief defines default permissions for new files */
#define RF_DEFAULT_MODE 0644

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
  CREATE_ONLY = 1 << 3, /**< Create a new fail and fail if it already exists */
  SHARED_ACCESS =
      1 << 4, /**< Enabled shared access for file(disabled by default) */
} fstream_type;

/**
 * @brief A struct representing a file on the harddrive
 */
typedef struct rx_file rx_file;

/**
 * @brief Open a file
 * @param type Flags for opening the file(defined in fstream_type)
 */
rx_file *_open(char *path, int type);

/**
 * @brief Closes the file handle/fd
 * @details
 * Will free the memory allocated to the rx_file object but not the memory for
 * the path(if manually allocated)
 */
short _close(rx_file *file);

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
 * @brief Return the size of the File
 * @details Will newly read the size using lseek or GetFileSizeEx on every call,
 * size is not saved in the struct
 */
ssize_t _get_size(rx_file *file);

/**
 * @brief Get the last error saved in the file.
 */
int _get_error(rx_file *file);

/**
 * @brief Set the file pointer.
 * @param offset Value by which the file pointer should be moved.
 * @param pos Starting value(defined by macro).
 * */
short _set_pointer(rx_file *file, int offset, short pos);

/**
 * @brief Copy the source file into the target directory.
 * @param destination_path Complete path the copy should have, including file
 *name and extension.
 * @details Will fail with ERROR_FILE_EXISTS(error field rx_file) if the target
 *file already exists.
 */
rx_file *_copy(rx_file *source_file, char *destination_path);

#endif

/** @} */
