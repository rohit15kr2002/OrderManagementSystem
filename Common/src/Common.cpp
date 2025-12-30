#include "FileMessageQueue.h"

// Define the static mutex here to avoid multiple definition errors
// and to ensure the Common library has at least one source file.
std::mutex FileMessageQueue::fileMtx_;
