#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <ncurses.h>

typedef struct {
	char title[100];       // TIT2
	char artist[100];      // TPE1
	char album[100];       // TALB
	char albumArtist[100]; // TPE2
	char trackNum[100];    // TRCK
	char length[100];      // TLEN
	char year[100];        // TYER
	char genre[100];       // TCON
//	char image[]; // APIC TODO: figure out how to handle images
} Tags;

uint32_t readSyncSafe(const uint8_t *b);
uint32_t readBe32(const uint8_t *b);
Tags parseId3v2(const char *filepath);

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

uint32_t readSyncSafe(const uint8_t *b)
{
	return ((uint32_t)(b[0] & 0x7f) << 21) |
				 ((uint32_t)(b[1] & 0x7f) << 14) |
				 ((uint32_t)(b[2] & 0x7f) << 7)  |
				 ((uint32_t)(b[3] & 0x7f));
}

uint32_t readBe32(const uint8_t *b)
{
	return ((uint32_t)b[0] << 24) |
				 ((uint32_t)b[1] << 16) |
				 ((uint32_t)b[2] << 8)  |
				 ((uint32_t)b[3]);
}

Tags parseId3v2(const char *filepath)
{
	FILE *fp = fopen(filepath, "rb");
	Tags tags = {};
	if (!fp)
	{
		perror("failed to open file");
		return tags;
	}

	uint8_t header[10];
	if (fread(header, 1, 10, fp) != 10 || memcmp(header, "ID3", 3) != 0)
	{
		printf("No ID3v2 tag found. \n");
		fclose(fp);
		return tags;
	}

	uint8_t version = header[3]; // 3 = v2.3, 4 = v2.4
  uint8_t flags = header[5];
	uint32_t tagSize = readSyncSafe(&header[6]);

	// read the entire tag payload into memory
	uint8_t *tagData = malloc(tagSize);
	if (!tagData || fread(tagData, 1, tagSize, fp) != tagSize)
	{
		free(tagData);
		fclose(fp);
		return tags;
	}
	fclose(fp);

	uint32_t pos = 0;

	// skip extended header if bit 6 (0x40) of flags is set
	if (flags & 0x40)
	{
		uint32_t extSize = (version == 4) ? readSyncSafe(&tagData[pos]) : readBe32(&tagData[pos]);
		pos += (version == 4) ? extSize : (extSize + 4);
	}

	// iterate through frames
	while (pos + 10 <= tagSize)
	{
		// padding reached (zeroes at the end of the tag)
		if (tagData[pos] == 0)
		{
			break;
		}

		char frameId[5] = {0};
		memcpy(frameId, &tagData[pos], 4);

		uint32_t frameSize = (version == 4) ? readSyncSafe(&tagData[pos + 4]) : readBe32(&tagData[pos + 4]);
		pos += 10;
		if (frameSize == 0 || pos + frameSize > tagSize)
		{
			break;
		}

		// text frames start with 'T'
		if (frameId[0] == 'T' && strcmp(frameId, "TXXX") != 0)
		{
			uint8_t encoding = tagData[pos];
			if (encoding == 0 || encoding == 3)
			{
				if (strcmp(frameId, "TIT2") == 0)
				{
						snprintf(tags.title, sizeof(tags.title), "%s", &tagData[pos + 1]);
				} else if (strcmp(frameId, "TPE1") == 0)
				{
						snprintf(tags.artist, sizeof(tags.artist), "%s", &tagData[pos + 1]);
				} else if (strcmp(frameId, "TPE2") == 0)
				{
						snprintf(tags.albumArtist, sizeof(tags.albumArtist), "%s", &tagData[pos + 1]);
				} else if (strcmp(frameId, "TALB") == 0)
				{
						snprintf(tags.album, sizeof(tags.album), "%s", &tagData[pos + 1]);
				} else if (strcmp(frameId, "TRCK") == 0)
				{
						snprintf(tags.trackNum, sizeof(tags.trackNum), "%s", &tagData[pos + 1]);
				} else if (strcmp(frameId, "TYER") == 0 || strcmp(frameId, "TDRC") == 0)
				{
						snprintf(tags.year, sizeof(tags.year), "%s", &tagData[pos + 1]);
				} else if (strcmp(frameId, "TCON") == 0)
				{
						snprintf(tags.genre, sizeof(tags.genre), "%s", &tagData[pos + 1]);
				}
				//printf("%s: %.*s\n", frameId, frameSize - 1, (char *)&tagData[pos + 1]);
			} else {
				//printf("%s: [UTF-16 encoded text - %u bytes]\n", frameId, frameSize - 1);
			}
		}

		pos += frameSize;
	}

	free(tagData);
	return tags;
}
