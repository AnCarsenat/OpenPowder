#include "CommandInterface.h"

CommandInterfacePtr CommandInterface::Create(GameController *newGameController, GameModel *newGameModel)
{
	return CommandInterfacePtr(new CommandInterface(newGameController, newGameModel));
}

void CommandInterfaceDeleter::operator ()(CommandInterface *ptr) const
{
	delete ptr;
}

void CommandInterface::OnTick()
{
}

void CommandInterface::Init()
{
}

bool CommandInterface::HandleEvent(const GameControllerEvent &event)
{
	return true;
}

bool CommandInterface::HaveSimGraphicsEventHandlers()
{
	return false;
}

int CommandInterface::Command(String command)
{
	return PlainCommand(command);
}

String CommandInterface::FormatCommand(String command)
{
	return PlainFormatCommand(command);
}

void CommandInterface::SetToolIndex(ByteString identifier, std::optional<int> index)
{
}

void CommandInterface::RemoveComponents()
{
}

std::vector<ModInfo> CommandInterface::GetMods()
{
	return {};
}

std::vector<ModRisk> CommandInterface::StartMod(ByteString name, bool acceptRisks)
{
	return {};
}

void CommandInterface::StopMod(ByteString name)
{
}

void CommandInterface::NoteError(const String &message)
{
}

void CommandInterface::RunShortcut(int action)
{
}

void CommandInterface::CollectModData(GameSave::ModData &data)
{
}

void CommandInterface::ApplyModData(const GameSave::ModData &data)
{
}
