# PlayerBots documentation

This folder holds the documentation for the PlayerBots module.

## Status

The documentation for the **new playerbot system** (strategies, triggers, actions, values, commands, configuration, random bot population, travel and questing) is **pending**. It is being written and will be added to this folder as separate files.

Until then, more information about the new system can be found on the **CMaNGOS Discord** (look for the playerbots channels). The file `playerbot/aiplayerbot.conf.dist.in` documents every setting inline (`mangosd --settings <name>` shows it too), and `.rndbot help` / `help` in game list the available commands.

## Available documents

| File | Content |
|---|---|
| [OldPartyBot.md](OldPartyBot.md) | Replacement for the deprecated in-core PlayerBot ("old playerbot" / "partybot"): the `AiPlayerbot.PartyBotOnly` compatibility mode, the related settings, and a command reference mapping every old command to this module. |
