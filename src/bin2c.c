#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
  if (argc != 3) {
    printf("Usage: %s <input_file> <output_header>\n", argv[0]);
    return 1;
  }

  FILE *fin = fopen(argv[1], "rb");
  if (!fin) {
    perror("Failed to open input file");
    return 1;
  }

  FILE *fout = fopen(argv[2], "w");
  if (!fout) {
    perror("Failed to open output file");
    fclose(fin);
    return 1;
  }

  // Get file size
  fseek(fin, 0, SEEK_END);
  long file_size = ftell(fin);
  fseek(fin, 0, SEEK_SET);

  fprintf(fout, "#ifndef APP_BINARY_H\n");
  fprintf(fout, "#define APP_BINARY_H\n\n");
  fprintf(fout, "unsigned char app_binary_data[] = {\n");

  unsigned char buffer[1024];
  size_t bytes_read;
  long total_written = 0;

  while ((bytes_read = fread(buffer, 1, sizeof(buffer), fin)) > 0) {
    for (size_t i = 0; i < bytes_read; i++) {
      fprintf(fout, "0x%02X, ", buffer[i]);
      total_written++;
      if (total_written % 12 == 0)
        fprintf(fout, "\n    ");
    }
  }

  fprintf(fout, "\n};\n\n");
  fprintf(fout, "unsigned long app_binary_size = %ld;\n\n", file_size);
  fprintf(fout, "#endif\n");

  fclose(fin);
  fclose(fout);

  printf("Successfully converted %s to %s\n", argv[1], argv[2]);
  return 0;
}
