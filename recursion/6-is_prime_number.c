#include "main.h"

/**
 * is_prime_helper - checks whether a number has a divisor
 * @n: the number to check
 * @divisor: the current divisor to test
 *
 * Return: 1 if prime, otherwise 0.
 */
int is_prime_helper(int n, int divisor)
{
	if (divisor > n / divisor)
		return (1);

	if (n % divisor == 0)
		return (0);

	return (is_prime_helper(n, divisor + 1));
}

/**
 * is_prime_number - checks if an integer is a prime number
 * @n: the number to check
 *
 * Return: 1 if prime, otherwise 0.
 */
int is_prime_number(int n)
{
	if (n < 2)
		return (0);

	return (is_prime_helper(n, 2));
}
