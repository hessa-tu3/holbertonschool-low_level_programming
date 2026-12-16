#include "main.h"
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

/**
 * read_textfile - reads a text file and prints it to POSIX stdout
 * @filename: name of the file to read
 * @letters: number of bytes to read and print
 *
 * Return: number of bytes read and printed, or 0 on failure.
 */
ssize_t read_textfile(const char *filename, size_t letters)
{
	int fd;
	char *buffer;
	ssize_t read_chars, written_chars;

	if (filename == NULL || letters == 0)
		return (0);

	fd = open(filename, O_RDONLY);
	if (fd == -1)
		return (0);

	buffer = malloc(letters);
	if (buffer == NULL)
	{
		close(fd);
		return (0);
	}

	read_chars = read(fd, buffer, letters);
	if (read_chars == -1)
	{
		free(buffer);
		close(fd);
		return (0);
	}

	written_chars = write(STDOUT_FILENO, buffer, read_chars);

	free(buffer);
	close(fd);

	if (written_chars != read_chars)
		return (0);

	return (read_chars);
}
