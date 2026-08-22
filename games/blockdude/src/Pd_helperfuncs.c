LCDBitmap* loadImageAtPath(int* path)
{
	int* outErr = NULL;
	return pd->graphics->loadBitmap(path, &outErr);
}

LCDBitmapTable* loadBitmapTableAtPath(int* path)
{
	int* outErr = NULL;
	return pd->graphics->loadBitmapTable(path, &outErr);
}

LCDFont* loadFontAtPath(int* path)
{
	int* outErr = NULL;
	return pd->graphics->loadFont(path, &outErr);
}
