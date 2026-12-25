#include "gui/Dock.h"

#include <catch2/catch_all.hpp>
#include <utility>
#include <vector>

#include "gui/input/InputDriverManager.h"

TEST_CASE("Dock toggle action names are derived from canonical titles", "[Dock]")
{
  CHECK(Dock::getToggleActionName("&Editor") == "windowActionToggleEditor");
  CHECK(Dock::getToggleActionName("&Console") == "windowActionToggleConsole");
  CHECK(Dock::getToggleActionName("C&ustomizer") == "windowActionToggleCustomizer");
  CHECK(Dock::getToggleActionName("Error &Log") == "windowActionToggleErrorLog");
  CHECK(Dock::getToggleActionName("&Animate") == "windowActionToggleAnimate");
  CHECK(Dock::getToggleActionName("&Font List") == "windowActionToggleFontList");
  CHECK(Dock::getToggleActionName("C&olor List") == "windowActionToggleColorList");
  CHECK(Dock::getToggleActionName("&Viewport Control") == "windowActionToggleViewportControl");
  CHECK(Dock::getToggleActionName("&AI Chat") == "windowActionToggleAIChat");
}

TEST_CASE("Legacy localized dock action aliases map unique translated names", "[Dock]")
{
  const std::vector<std::pair<QString, QString>> germanTitles = {
    {"&Editor", "&Editor"},        {"&Console", "&Konsole"},
    {"C&ustomizer", "&Anpassung"}, {"Error &Log", "&Fehlerliste"},
    {"&Animate", "A&nimation"},    {"&Font List", "&Schriftenliste"},
    {"C&olor List", "Farb&liste"}, {"&Viewport Control", "Ans&ichtssteuerung"},
    {"&AI Chat", "KI-&Chat"},
  };

  const auto aliases = Dock::buildLegacyToggleActionAliases(germanTitles);

  CHECK(aliases.size() == 8);
  CHECK(aliases.count("windowActionToggleEditor") == 0);
  CHECK(aliases.at("windowActionToggleKonsole") == "windowActionToggleConsole");
  CHECK(aliases.at("windowActionToggleAnpassung") == "windowActionToggleCustomizer");
  CHECK(aliases.at("windowActionToggleFehlerliste") == "windowActionToggleErrorLog");
  CHECK(aliases.at("windowActionToggleAnimation") == "windowActionToggleAnimate");
  CHECK(aliases.at("windowActionToggleSchriftenliste") == "windowActionToggleFontList");
  CHECK(aliases.at("windowActionToggleFarbliste") == "windowActionToggleColorList");
  CHECK(aliases.at("windowActionToggleAnsichtssteuerung") == "windowActionToggleViewportControl");
  CHECK(aliases.at("windowActionToggleKIChat") == "windowActionToggleAIChat");
}

TEST_CASE("Legacy localized dock action aliases skip ambiguous and colliding names", "[Dock]")
{
  const std::vector<std::pair<QString, QString>> titles = {
    {"&Editor", "&Editor"},       {"&Console", "&Editor"},
    {"Error &Log", "&Duplicate"}, {"&Viewport Control", "&Duplicate"},
    {"&Animate", "&Unique"},
  };

  const auto aliases = Dock::buildLegacyToggleActionAliases(titles);

  CHECK(aliases.size() == 1);
  CHECK(aliases.at("windowActionToggleUnique") == "windowActionToggleAnimate");
  CHECK(aliases.count("windowActionToggleEditor") == 0);
  CHECK(aliases.count("windowActionToggleDuplicate") == 0);
}

TEST_CASE("InputDriverManager resolves registered action aliases", "[InputDriverManager]")
{
  auto *manager = InputDriverManager::instance();
  const QString legacy = "windowActionToggleTestLegacyKonsole";
  const QString canonical = "windowActionToggleTestCanonicalConsole";

  CHECK(manager->resolveActionName(legacy) == legacy);
  manager->registerActionAlias(legacy, canonical);
  CHECK(manager->resolveActionName(legacy) == canonical);
  CHECK(manager->resolveActionName(canonical) == canonical);
}
