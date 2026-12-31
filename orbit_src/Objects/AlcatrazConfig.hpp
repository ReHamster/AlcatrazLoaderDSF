#pragma once

#include "pch.h"

namespace AlcatrazUplayR2
{
	struct AlcatrazConfig
	{
		Variant dataVariant;
		bool borderlessWindow = true;
		bool discordRichPresence = true;
		bool exceptionHandler = true;
		bool voiceChat = false;
	};

} // namespace AlcatrazUplayR2
