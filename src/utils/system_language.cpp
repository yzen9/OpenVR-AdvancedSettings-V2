#include "system_language.h"
#include <QLocale>

namespace system_language
{
QStringList preferred()
{
    // The display languages, not the regional format: a PC in English with
    // French dates stays in English.
    return QLocale::system().uiLanguages();
}

QString pick( const QStringList& preferredLanguages,
              const QStringList& available,
              const QString& sourceLanguage )
{
    for ( const auto& name : preferredLanguages )
    {
        const QLocale locale( name );
        // Unix systems without a configured language report "C"
        if ( locale.language() == QLocale::C )
        {
            continue;
        }
        const auto language = QLocale::languageToCode( locale.language() );
        if ( language == sourceLanguage )
        {
            return sourceLanguage;
        }
        // Chinese is split by script, so Hong Kong gets the Traditional
        // translation and Singapore the Simplified one.
        const auto chinese
            = locale.script() == QLocale::TraditionalChineseScript
                  ? QStringLiteral( "zh_TW" )
                  : QStringLiteral( "zh_CN" );
        for ( const auto& candidate :
              { locale.name(),
                locale.language() == QLocale::Chinese ? chinese : language } )
        {
            if ( available.contains( candidate ) )
            {
                return candidate;
            }
        }
    }
    return sourceLanguage;
}
} // namespace system_language
