#include "main.h"
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/**
 * close_file - closes a file descriptor
 * @fd: file descriptor to close
 *
 * Return: Nothing.
 */
void close_file(int fd)
{
	if (close(fd) == -1)
	{
		dprintf(STDERR_FILENO, "Error: Can't close fd %d\n", fd);
		exit(100);
	}
}

/**
 * copy_data - copies data from one file to another
 * @fd_from: source file descriptor
 * @fd_to: destination file descriptor
 * @file_from: source file name
 * @file_to: destination file name
 *
 * Return: Nothing.
 */
void copy_data(int fd_from, int fd_to, const char *file_from,
	       const char *file_to)
{
	char buffer[1024];
	ssize_t bytes_read, bytes_written;
	size_t total_written;

	while ((bytes_read = read(fd_from, buffer, sizeof(buffer))) > 0)
	{
		total_written = 0;
		while (total_written < (size_t)bytes_read)
		{
			bytes_written = write(fd_to, buffer + total_written,
					      bytes_read - total_written);
			if (bytes_written <= 0)
			{
				close_file(fd_from);
				close_file(fd_to);
				dprintf(STDERR_FILENO,
					"Error: Can't write to %s\n", file_to);
				exit(99);
			}
			total_written += (size_t)bytes_written;
		}
	}

	if (bytes_read == -1)
	{
		close_file(fd_from);
		close_file(fd_to);
		dprintf(STDERR_FILENO,
			"Error: Can't read from file %s\n", file_from);
		exit(98);
	}
}

/**
 * main - copies the content of a file to another file
 * @argc: number of arguments
 * @argv: array of arguments
 *
 * Return: 0 on success, or an error code on failure.
 */
int main(int argc, char **argv)
{
	int fd_from, fd_to;

	if (argc != 3)
	{
		dprintf(STDERR_FILENO, "Usage: cp file_from file_to\n");
		exit(97);
	}

	fd_from = open(argv[1], O_RDONLY);
	if (fd_from == -1)
	{
		dprintf(STDERR_FILENO,
			"Error: Can't read from file %s\n", argv[1]);
		exit(98);
	}

	fd_to = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0664);
	if (fd_to == -1)
	{
		close_file(fd_from);
		dprintf(STDERR_FILENO, "Error: Can't write to %s\n", argv[2]);
		exit(99);
	}

	copy_data(fd_from, fd_to, argv[1], argv[2]);

	close_file(fd_from);
	close_file(fd_to);

	return (0);
}
