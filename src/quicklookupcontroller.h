#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;

/**
 * Opt-in quick lookup controller querying Wiktionary -> DictionaryAPI ->
 * Wikipedia on demand. Disabled by default; sends nothing until search() is
 * called while enabled is true. Recents are kept strictly in memory.
 */
class QuickLookupController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString query READ query NOTIFY queryChanged)
    Q_PROPERTY(QString title READ title NOTIFY resultChanged)
    Q_PROPERTY(QString summary READ summary NOTIFY resultChanged)
    Q_PROPERTY(QString source READ source NOTIFY resultChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QStringList recents READ recents NOTIFY recentsChanged)

public:
    explicit QuickLookupController(QObject *parent = nullptr);
    ~QuickLookupController() override;

    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

    bool loading() const { return m_loading; }
    QString query() const { return m_query; }
    QString title() const { return m_title; }
    QString summary() const { return m_summary; }
    QString source() const { return m_source; }
    QString error() const { return m_error; }
    QStringList recents() const { return m_recents; }

    Q_INVOKABLE void search(const QString &q);
    Q_INVOKABLE void clear();

Q_SIGNALS:
    void enabledChanged();
    void loadingChanged();
    void queryChanged();
    void resultChanged();
    void errorChanged();
    void recentsChanged();

private:
    enum class Provider {
        Wiktionary,
        DictionaryApi,
        Wikipedia
    };

    void startProviderRequest(Provider provider, const QString &query, quint64 generation);
    void handleReply(QNetworkReply *reply, Provider provider, const QString &query, quint64 generation);
    void fallbackOrFail(Provider failedProvider, const QString &query, quint64 generation);
    void addRecent(const QString &query);

    void abortActiveReply();
    void setLoading(bool loading);
    void setQuery(const QString &query);
    void setResult(const QString &title, const QString &summary, const QString &source);
    void setError(const QString &error);

    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_activeReply = nullptr;
    quint64 m_requestGeneration = 0;

    bool m_enabled = false;
    bool m_loading = false;
    QString m_query;
    QString m_title;
    QString m_summary;
    QString m_source;
    QString m_error;
    QStringList m_recents;
};
