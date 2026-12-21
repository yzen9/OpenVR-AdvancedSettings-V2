#pragma once
#include <QString>
#include <QStringList>

// Finds the language of the interface from the languages of the PC.
namespace system_language
{
// Display languages of the system, most wanted first ("fr-FR", "en-US").
[[nodiscard]] QStringList preferred();

// First preferred language that has a translation, sourceLanguage otherwise.
// available holds locales as in the translation files ("fr", "zh_TW").
[[nodiscard]] QString pick( const QStringList& preferredLanguages,
                            const QStringList& available,
                            const QString& sourceLanguage );
} // namespace system_language
