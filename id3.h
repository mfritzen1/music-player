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