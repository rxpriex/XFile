#include <asm-generic/errno-base.h>
#include <assert.h>
#include <rx_file.h>
#include <stdint.h>
#include <stdio.h>

void print_file_contents(rx_file *file) {
  long size;
  uint8_t *buffer = _read(file, _get_size(file), &size);
  for (int i = 0; i < size; i++) {
    printf("%i (%c)\n", *buffer, *buffer == 10 ? ' ' : *((char *)buffer));
    buffer++;
  }
}

int main(int argc, char **argv) {
  if (argc == 2) {
    rx_file *file = _open(argv[1], 0);
    if (!_exists(file)) {
      printf("Creating file %s\n", argv[1]);
      file = _open(argv[1], CREATE_ONLY);
      if (!_exists(file)) {
        printf("Error while creating file %s -> %i\n", argv[1],
               _get_error(file));
        return -1;
      }
    }
    printf("File size: %li bytes\n", _get_size(file));
    printf("Content: %s\n", (char *)_read(file, _get_size(file), NULL));

    _close(file);
  } else if (argc == 3) {
    rx_file *source = _open(argv[1], 0);
    if (!_exists(source)) {
      printf("Source File doesnt exist!\n");
      return -1;
    }
    rx_file *result = _copy(source, argv[2]);
    if (!_exists(result)) {
      if (_get_error(result) == ERROR_FILE_EXISTS)
        printf("Target %s already exists\n", argv[2]);
      else
        printf("Target %s couldnt be created(%i)\n", argv[2],
               _get_error(result));
    }
    _close(source);
    _close(result);
  }

  return 0;
}
