#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#ifndef ID3
	#define ID3
	#include "id3.h"
#endif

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