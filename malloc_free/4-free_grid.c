#include <stdlib.h>
#include "main.h"

/**
 * free_grid - Frees a 2D grid created by alloc_grid
 * @grid: The grid to free
 * @height: Number of rows
 */
void free_grid(int **grid, int height)
{
	int i;

	if (grid == NULL)
		return;
	for (i = 0; i < height; i++)
		free(grid[i]);
	free(grid);
}
