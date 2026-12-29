#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ncurses.h>

#ifndef ID3
	#define ID3
	#include "id3.h"
#endif

int main()
{
	int numWindows = 0;
	int windowWidth = 100;
	int windowHeight = 9;
	int ch;
	int selected = 0;
	const char *path = "../../Music/Physical Music/2Cellos/2Cellos";
	DIR *dir = opendir(path);
	char **fileNames = NULL;
	int capacity = 0;

	if (dir == NULL)
	{
		perror("Failed to open directory");
		return 1;
	}

	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL)
	{
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
		{
			continue;
		}

		if (numWindows >= capacity)
		{
			capacity = (capacity == 0) ? 8 : capacity * 2;
			char **temp = realloc(fileNames, capacity * sizeof(char *));
			if (temp == NULL)
			{
				perror("Error reallocating memory for filenames");
				for (int i = 0; i < numWindows; i++)
				{
					free(fileNames[i]);
				}
				free(fileNames);
				closedir(dir);
				return 1;
			}
			fileNames = temp;
		}

		fileNames[numWindows] = strdup(entry->d_name);
		if (fileNames[numWindows] == NULL)
		{
			perror("Error assigning file names to array");
			for (int i = 0; i < numWindows; i++)
			{
				free(fileNames[i]);
			}
			free(fileNames);
			closedir(dir);
			return 1;
		}
		numWindows++;
	}

	closedir(dir);

	initscr();            // initialize ncurses
	cbreak();             // disable line buffering (pass keys immediately)
	noecho();             // dont't print typed characters to screen
	keypad(stdscr, TRUE); // enable arrow and function keys

	refresh();

	if (has_colors())
	{
		start_color();
		init_pair(1, COLOR_WHITE, COLOR_BLUE);
		init_pair(2, COLOR_WHITE, COLOR_BLACK);
	}

	WINDOW **wins = malloc(numWindows * sizeof(WINDOW *));
	if (wins == NULL)
	{
		endwin();
		return 1;
	}

	for (int i = 0; i < numWindows; i++)
	{
		int startX = 3;
		int startY = i * windowHeight;

		wins[i] = newwin(windowHeight, windowWidth, startY, startX);

	char fullFilepath[strlen(path) + strlen(fileNames[i]) + 2];
		if (wins[i] != NULL)
		{
			box(wins[i], 0, 0);
//			mvwprintw(wins[i], 1, 2, "%s", fileNames[i]);
			snprintf(fullFilepath, sizeof(fullFilepath), "%s/%s", path, fileNames[i]);
			//printf("%s\n", fullFilepath);

			Tags tags = parseId3v2(fullFilepath);
			mvwprintw(wins[i], 1, 2, "Title: %s", tags.title);
			mvwprintw(wins[i], 2, 2, "Artist: %s", tags.artist);
			mvwprintw(wins[i], 3, 2, "Album Artist: %s", tags.albumArtist);
			mvwprintw(wins[i], 4, 2, "Album: %s", tags.album);
			mvwprintw(wins[i], 5, 2, "Track Num: %s", tags.trackNum);
			mvwprintw(wins[i], 6, 2, "Year: %s", tags.year);
			mvwprintw(wins[i], 7, 2, "Genre: %s", tags.genre);

			wrefresh(wins[i]);
		}


	}

	while ((ch = getch()) != 'q')
	{
		if (ch == 106)
		{
			selected++;
			if (selected >= numWindows)
			{
				selected = 0;
			}
		}
		else if (ch == 107)
		{
			selected--;
			if (selected < 0)
			{
				selected = numWindows - 1;
			}
		}

		for (int i = 0; i < numWindows; i++)
		{
			wbkgd(wins[i], COLOR_PAIR(2));

			if (selected == i)
			{
				wbkgd(wins[i], COLOR_PAIR(1));
			}

			wrefresh(wins[i]);
		}
	}

	for (int i = 0; i < numWindows; i++)
	{
		if (wins[i] != NULL)
		{
			delwin(wins[i]);
		}
	}


	free(wins);
	endwin();

	return 0;
}
