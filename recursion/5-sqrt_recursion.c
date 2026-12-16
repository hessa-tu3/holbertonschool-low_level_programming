#include "main.h"

/**
 * sqrt_helper - searches for the natural square root
 * @n: the number to find the square root of
 * @guess: the current candidate
 *
 * Return: the square root, or -1 if none exists.
 */
int sqrt_helper(int n, int guess)
{
	if (guess > n / guess)
		return (-1);

	if (guess == n / guess && n % guess == 0)
		return (guess);

	return (sqrt_helper(n, guess + 1));
}

/**
 * _sqrt_recursion - returns the natural square root of a number
 * @n: the number to find the square root of
 *
 * Return: the natural square root, or -1 if none exists.
 */
int _sqrt_recursion(int n)
{
	if (n < 0)
		return (-1);

	if (n == 0)
		return (0);

	return (sqrt_helper(n, 1));
}
