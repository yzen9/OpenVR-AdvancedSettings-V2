#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <vector>

// application namespace
namespace advsettings
{
// forward declaration
class OverlayController;

// One setting a global profile may carry. Profiles only ever touch entries of
// this table, each mapped to a real Q_PROPERTY with a working WRITE accessor.
struct ProfileField
{
    const char* section; // "performance", "interface", ...
    const char* key; // key inside the section in the profile JSON
    const char* controller; // which controller owns the property
    const char* property; // Q_PROPERTY name
    char type; // 'b' bool, 'i' int, 'd' double, 's' string
    double min;
    double max;
};

const std::vector<ProfileField>& profileFields();

namespace profile_rules
{
    constexpr int k_maxNameLength = 48;
    constexpr int k_maxDescriptionLength = 160;
    constexpr int k_formatVersion = 1;
    constexpr auto k_exchangeSuffix = ".ovrasprofile.json";
    // gaming, simulation, social, general, custom
    const QStringList& categories();
} // namespace profile_rules

// Collapses whitespace, strips control characters and limits the length.
QString cleanProfileText( const QString& s, int maxLen );

// Validates one value against its field. Returns an invalid QVariant when the
// value can't be used. Pure function, unit tested.
QVariant sanitizeProfileValue( const ProfileField& field,
                               const QVariant& value );

// Validates a whole profile document, dropping unknown sections and keys and
// clamping values. Pure function, unit tested.
QJsonObject sanitizeProfile( const QJsonObject& profile );

// File name for exporting a profile into folder. A file that belongs to another
// profile is never reused, exporting the same profile again replaces its file.
QString profileExportFileName( const QString& folder,
                               const QString& name,
                               const QString& id );

// Global profiles: named snapshots of settings across tabs (performance,
// appearance, chaperone, playspace, and links to the existing video,
// chaperone and audio profiles).
class ProfilesTabController : public QObject
{
    Q_OBJECT
    Q_PROPERTY( QVariantList profiles READ profiles NOTIFY profilesChanged )
    Q_PROPERTY( QString activeProfileId READ activeProfileId NOTIFY
                    activeProfileChanged )
    Q_PROPERTY( QVariantList sections READ sections CONSTANT )
    Q_PROPERTY( QString exchangeFolder READ exchangeFolder CONSTANT )
    Q_PROPERTY( QVariantList importableFiles READ importableFiles NOTIFY
                    importableFilesChanged )

public:
    void initStage2( OverlayController* parent, bool safeMode );

    QVariantList profiles() const;
    QString activeProfileId() const;
    QVariantList sections() const;
    QString exchangeFolder() const;
    QVariantList importableFiles() const;

    // Built-in templates, exposed for tests.
    static QJsonArray builtinProfiles();

public slots:
    // Snapshot of the current state, limited to the chosen sections.
    QString createProfile( QString name,
                           QString description,
                           QString category,
                           QStringList sections );
    bool updateProfileFromCurrent( QString id, QStringList sections );
    bool renameProfile( QString id, QString name, QString description );
    QString duplicateProfile( QString id );
    bool deleteProfile( QString id );
    // Returns the number of settings applied, -1 on failure.
    int applyProfile( QString id );
    QVariantMap profileDetails( QString id ) const;
    // key: videoProfile, chaperoneProfile or audioProfile. Empty name unlinks.
    bool setProfileLink( QString id, QString key, QString name );
    QString exportProfile( QString id );
    bool importProfile( QString fileName );
    void refreshImportableFiles();
    void openExchangeFolder();

signals:
    void profilesChanged();
    void activeProfileChanged();
    void importableFilesChanged();
    // severity: 0 info, 1 success, 2 warning, 3 error
    void notify( QString message, int severity );

private:
    QObject* controllerByName( const QString& name ) const;
    QJsonObject captureSections( const QStringList& sections ) const;
    int findIndex( const QString& id ) const;
    QString uniqueId( const QString& base ) const;
    void load();
    bool save();
    QString storagePath() const;

    OverlayController* m_parent = nullptr;
    QJsonArray m_userProfiles;
    // The file exists but couldn't be read, and no copy of it was made
    bool m_storageUnreadable = false;
    QVariantList m_importable;
};

} // namespace advsettings
