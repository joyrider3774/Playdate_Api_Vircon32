//
// progress.c
//
#include "progress.h"
#include "../utils/pd_pointer.h"

int highestCompletedLevel = 0;
int* tryCounter;

// upstream builds the save-file TEXT via `sys->formatString(&str, "%d\n",
// ...)` / `"%s%d ", ...)` (no varargs on this dialect) - replaced with
// manual itoa()+strcat() into a fixed buffer, same "N\n c0 c1 c2 ... "
// format as before since this is a format this game only ever
// reads/writes itself (not a real .obl asset), so nothing else needs to
// stay compatible with it.
void saveHighestCompleted(void)
{
	SDFile* saveFile = pd->file->open("save", kFileWrite);

	int[1024] buf;
	int[16] num;
	itoa(highestCompletedLevel, buf, 10);
	strcat(buf, "\n");

	for (int i = 0; i < highestCompletedLevel + 1; i++) {
		itoa(tryCounter[i], num, 10);
		strcat(buf, num);
		strcat(buf, " ");
	}

	pd->file->write(saveFile, buf, strlen(buf));
	pd->file->close(saveFile);
}

void saveLastPlayedLevel(int level)
{
	SDFile* saveFile = pd->file->open("last_played", kFileWrite);

	int[16] buf;
	itoa(level, buf, 10);
	strcat(buf, "\n");

	pd->file->write(saveFile, buf, strlen(buf));
	pd->file->close(saveFile);
}

int parseIntWord(int* word)
{
	int i = 0;
	bool neg = false;
	if (word[0] == '-') {
		neg = true;
		i = 1;
	}
	int value = 0;
	while (word[i] != 0) {
		value = value * 10 + (word[i] - '0');
		i++;
	}
	if (neg) return -value;
	return value;
}

int readIntFromFile(SDFile* file)
{
	int[32] word;
	int count = 0;
	int[1] ch;
	int result = pd->file->read(file, ch, 1);

	while (result > 0 && (ch[0] == ' ' || ch[0] == '\n')) {
		result = pd->file->read(file, ch, 1);
	}

	while (result > 0 && ch[0] != ' ' && ch[0] != '\n') {
		word[count] = ch[0];
		count++;
		result = pd->file->read(file, ch, 1);
	}
	word[count] = 0;

	return parseIntWord(word);
}

void loadHighestCompletedSave(void)
{
	SDFile* saveFile = pd->file->open("save", kFileReadData);

	if (saveFile != NULL) {
		// Get first number in file: number of completed levels
		highestCompletedLevel = readIntFromFile(saveFile);

		// Get the number of levels (subsequent numbers)
		tryCounter = malloc((highestCompletedLevel + 1) * sizeof(int));
		for (int i = 0; i < highestCompletedLevel + 1; i++) {
			tryCounter[i] = readIntFromFile(saveFile);
		}

		pd->file->close(saveFile);
	} else {
		tryCounter = malloc(sizeof(int));
		tryCounter[0] = 0;
	}
}

int getLastPlayedLevel(void)
{
	SDFile* saveFile = pd->file->open("last_played", kFileReadData);

	int lastPlayed;

	if (saveFile != NULL) {
		lastPlayed = readIntFromFile(saveFile);
		pd->file->close(saveFile);
	} else {
		lastPlayed = 0;
	}

	return lastPlayed;
}

bool isLevelUnlocked(int selected) { return selected <= highestCompletedLevel; }
int getLevelAttempts(int selected) { return tryCounter[selected]; }

/// This function is called when a level is completed, and increases the size of tryCounter to make room for attempts on
/// the next level
void markLevelCompleted(int unlocked)
{
	if (unlocked > highestCompletedLevel) {
		highestCompletedLevel = unlocked;
		tryCounter = realloc(tryCounter, (highestCompletedLevel + 1) * sizeof(int));
		tryCounter[highestCompletedLevel] = 0;
		saveHighestCompleted();
	}
}

void increaseLevelAttemptCount(int level)
{
	tryCounter[level] += 1;
	saveHighestCompleted();

	saveLastPlayedLevel(level);
}
