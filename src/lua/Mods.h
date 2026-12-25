#pragma once
#include "common/String.h"
#include <vector>

// A call that a script could use to do more than change the game.
struct ModRisk
{
	ByteString call; // such as os.execute
	String reason;
};

struct ModInfo
{
	ByteString name; // that of the file or folder
	String title;
	String version;
	String description;
	bool enabled = false; // wanted by the user
	bool loaded = false;
	String error;
	std::vector<ModRisk> newRisks; // not accepted by the user yet, the mod is not loaded because of these
};

// Looks for such calls in the text of a script. This warns about careless and openly harmful scripts, it does not
// stop one that is written to get around it.
std::vector<ModRisk> FindModRisks(const ByteString &source);
