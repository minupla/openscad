#pragma once

#include <QAction>
#include <QDockWidget>
#include <QString>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class Dock : public QDockWidget
{
  Q_OBJECT

public:
  Dock(QWidget *parent = nullptr);
  virtual ~Dock();

  void setName(const QString& name_);
  [[nodiscard]] QString getName() const;

  void setNameSuffix(const QString& namesuffix_);
  void setTitleBarVisibility(bool isVisible);
  void updateTitle();

  static QString getBaseName(const QString& title);
  static QString getToggleActionName(const QString& canonicalTitle);
  static std::unordered_map<std::string, std::string> buildLegacyToggleActionAliases(
    const std::vector<std::pair<QString, QString>>& canonicalAndLocalizedTitles);

public slots:
  void onTopLevelStatusChanged(bool);

private:
  QString name;
  QString namesuffix;
  QWidget *dockTitleWidget;
};
