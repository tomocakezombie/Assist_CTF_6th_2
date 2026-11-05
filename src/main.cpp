// logscan - a tiny log analyzer
// Counts INFO / WARN / ERROR lines in a log file and prints a summary.

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>

using namespace std;

struct Config
{
    string dbHost;
    int dbPort;
    string dbUser;
    string dbPassword;
    string apiKey;
};

static string getEnv(const char *name, const string &fallback = "")
{
    const char *value = getenv(name);
    if (value == nullptr || *value == '\0')
    {
        return fallback;
    }
    return value;
}

// Load configuration from environment variables.
// Falls back to sane defaults for non-secret values.
static Config loadConfig()
{
    Config cfg;
    cfg.dbHost = getEnv("DB_HOST", "localhost");
    cfg.dbUser = getEnv("DB_USER", "postgres");
    cfg.dbPassword = getEnv("DB_PASSWORD");
    cfg.apiKey = getEnv("API_KEY");

    try
    {
        cfg.dbPort = stoi(getEnv("DB_PORT", "5432"));
    }
    catch (const exception &)
    {
        cerr << "[warn] invalid DB_PORT, using 5432" << endl;
        cfg.dbPort = 5432;
    }
    return cfg;
}

// Returns a masked version of a secret (e.g. "ab******").
static string mask(const string &secret)
{
    if (secret.empty())
    {
        return "(not set)";
    }
    if (secret.size() <= 2)
    {
        return string(secret.size(), '*');
    }
    return secret.substr(0, 2) + string(secret.size() - 2, '*');
}

static string detectLevel(const string &line)
{
    if (line.find("ERROR") != string::npos)
        return "ERROR";
    if (line.find("WARN") != string::npos)
        return "WARN";
    if (line.find("INFO") != string::npos)
        return "INFO";
    return "OTHER";
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        cerr << "usage: " << argv[0] << " <logfile>" << endl;
        return 1;
    }

    Config cfg = loadConfig();

    cout << "== logscan ==" << endl;
    cout << "db      : " << cfg.dbUser << "@" << cfg.dbHost << ":" << cfg.dbPort << endl;
    cout << "db pass : " << mask(cfg.dbPassword) << endl;
    cout << "api key : " << mask(cfg.apiKey) << endl;
    cout << endl;

    ifstream in(argv[1]);
    if (!in)
    {
        cerr << "error: cannot open " << argv[1] << endl;
        return 1;
    }

    map<string, int> counts;
    string line;
    int total = 0;
    while (getline(in, line))
    {
        if (line.empty())
            continue;
        counts[detectLevel(line)]++;
        total++;
    }

    cout << "total lines: " << total << endl;
    for (const auto &kv : counts)
    {
        cout << "  " << left << setw(6) << kv.first << " " << kv.second << endl;
    }

    // TODO: upload summary to the reporting API using cfg.apiKey
    // TODO: store results in the database
    return 0;
}
