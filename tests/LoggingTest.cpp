#include "logging/ILogger.h"
#include "logging/Logging.h"

#include <cstdio>
#include <string>
#include <vector>

namespace {

int g_nFailures = 0;

void ExpectTrue(bool bValue, const char* pszMessage)
{
	if (!bValue)
	{
		++g_nFailures;
		std::fprintf(stderr, "FAIL: %s\n", pszMessage);
	}
}

void ExpectEqString(const std::string& sActual, const std::string& sExpected, const char* pszMessage)
{
	if (sActual != sExpected)
	{
		++g_nFailures;
		std::fprintf(
			stderr,
			"FAIL: %s (got '%s', expected '%s')\n",
			pszMessage,
			sActual.c_str(),
			sExpected.c_str());
	}
}

class CFakeLogger : public ILogger
{
public:
	CFakeLogger()
		: m_nInitCount(0)
	{
	}

	virtual void Init()
	{
		++m_nInitCount;
	}

	virtual void Debug(const std::string& sMess)
	{
		m_debug.push_back(sMess);
	}

	virtual void Info(const std::string& sMess)
	{
		m_info.push_back(sMess);
	}

	virtual void Warn(const std::string& sMess)
	{
		m_warn.push_back(sMess);
	}

	virtual void Error(const std::string& sMess)
	{
		m_error.push_back(sMess);
	}

	int                      m_nInitCount;
	std::vector<std::string> m_debug;
	std::vector<std::string> m_info;
	std::vector<std::string> m_warn;
	std::vector<std::string> m_error;
};

void TestFormatPrintfPlain()
{
	ExpectEqString(FormatPrintf("hello"), "hello", "plain format copies the string");
}

void TestFormatPrintfWithArgs()
{
	ExpectEqString(
		FormatPrintf("Failed to open (%s) code %d", "Tags.db", 5),
		"Failed to open (Tags.db) code 5",
		"printf specifiers are filled");
}

void TestFormatPrintfStdStringViaCStr()
{
	const std::string sPath = "C:\\temp\\Tags.db";
	ExpectEqString(
		FormatPrintf("Attempting to add file [%s] to database", sPath.c_str()),
		"Attempting to add file [C:\\temp\\Tags.db] to database",
		"std::string is passed to %s through c_str()");
}

void TestFormatPrintfEmpty()
{
	ExpectEqString(FormatPrintf(""), "", "empty format yields empty string");
}

void TestFormatPrintfTruncates()
{
	const std::string sLong(static_cast<size_t>(LOG_BUF_SIZE + (LOG_BUF_SIZE / 2)), 'A');
	const std::string sOut = FormatPrintf("%s", sLong.c_str());
	ExpectTrue(sOut.size() == (LOG_BUF_SIZE - 1), "messages longer than LOG_BUF_SIZE-1 are truncated");
}

void TestLoggerRegistryAndMacros()
{
	CFakeLogger Fake;
	CLoggerRegistry::Instance().SetLogger(Fake);

	LOGERR("tag store is NULL");
	LOGWARN("blocked: %s", "no files");
	LOGINFO("added file");
	LOGDBG("id %d", 12);

	ExpectTrue(1 == Fake.m_error.size(), "LOGERR records one error");
	ExpectTrue(1 == Fake.m_warn.size(), "LOGWARN records one warning");
	ExpectTrue(1 == Fake.m_info.size(), "LOGINFO records one info");
	ExpectTrue(1 == Fake.m_debug.size(), "LOGDBG records one debug");

	ExpectTrue(
		Fake.m_error[0].find("tag store is NULL") != std::string::npos,
		"LOGERR includes the caller message");
	ExpectTrue(
		Fake.m_error[0].find("TestLoggerRegistryAndMacros") != std::string::npos,
		"LOGERR prepends __FUNCTION__");
	ExpectTrue(
		Fake.m_warn[0].find("blocked: no files") != std::string::npos,
		"LOGWARN formats extra arguments");
}

} /* anonymous namespace */

int RunLoggingTests()
{
	g_nFailures = 0;
	TestFormatPrintfPlain();
	TestFormatPrintfWithArgs();
	TestFormatPrintfStdStringViaCStr();
	TestFormatPrintfEmpty();
	TestFormatPrintfTruncates();
	TestLoggerRegistryAndMacros();

	if (0 != g_nFailures)
	{
		std::fprintf(stderr, "LoggingTest: %d failure(s)\n", g_nFailures);
	}
	else
	{
		std::printf("LoggingTest: all tests passed\n");
	}
	return g_nFailures;
}
