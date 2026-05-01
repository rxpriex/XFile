#include <XFile/rx_file.h>
#include <asm-generic/errno-base.h>
#include <assert.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>

void _handle_file(rx_file *file) { printf("%s\n", _get_path(file)); }

int main(int argc, char **argv) {
  assert(argc > 2);
  rx_file *initial_dir = _open(argv[1], 0);
  rx_file *result = _find(argv[2], _open(argv[1], 0), 0, &_handle_file);
  if (result) {
    while (result) {
      printf("%s\n", _get_path(result));
      result = _get_next(result);
    }
  } else {
    printf("File not found\n");
  }
}
