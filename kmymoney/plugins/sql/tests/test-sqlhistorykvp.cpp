/*
    SPDX-FileCopyrightText: 2026 Ralf Habacker <ralf.habacker@freenet.de>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "test-sqlhistorykvp.h"

#include <QTest>

#include "../mymoneystoragesql_p.h"
#include "mymoneyaccount.h"
#include "mymoneymoney.h"

QTEST_GUILESS_MAIN(SqlHistoryKvpTest)

void SqlHistoryKvpTest::testToPairs()
{
    MyMoneyAccount account;
    account.setValue(QLatin1String("iban"), QLatin1String("DE98 2655 1540 0129 8910 40"));
    QVERIFY(account.addReconciliation(QDate(2024, 1, 1), MyMoneyMoney(-123, 1)));
    QVERIFY(account.addReconciliation(QDate(2024, 1, 2), MyMoneyMoney(321, 1)));
    QVERIFY(account.addStatementBalance(QDate(2024, 1, 3), MyMoneyMoney(222, 1)));
    QVERIFY(account.addStatementBalance(QDate(2024, 1, 4), MyMoneyMoney(-179, 1)));

    const auto pairs = accountPairsForStorage(account);
    QCOMPARE(pairs.count(), 3);
    QCOMPARE(pairs.value(QLatin1String("iban")), QLatin1String("DE98 2655 1540 0129 8910 40"));
    QCOMPARE(pairs.value(QLatin1String("reconciliationHistory")), QLatin1String("2024-01-01:-123/1;2024-01-02:321/1"));
    QCOMPARE(pairs.value(QLatin1String("statementBalanceHistory")), QLatin1String("2024-01-03:222/1;2024-01-04:-179/1"));

    // the account itself is not touched
    QCOMPARE(account.pairs().count(), 1);
}

void SqlHistoryKvpTest::testToPairsWithoutHistory()
{
    MyMoneyAccount account;
    account.setValue(QLatin1String("lastStatementBalance"), QLatin1String("-179/1"));

    const auto pairs = accountPairsForStorage(account);
    QCOMPARE(pairs.count(), 1);
    QVERIFY(!pairs.contains(QLatin1String("reconciliationHistory")));
    QVERIFY(!pairs.contains(QLatin1String("statementBalanceHistory")));
}

void SqlHistoryKvpTest::testFromPairs()
{
    MyMoneyAccount account;
    account.setValue(QLatin1String("lastStatementBalance"), QLatin1String("-179/1"));
    account.setValue(QLatin1String("reconciliationHistory"), QLatin1String("2024-01-01:-123/1;2024-01-02:321/1"));
    // trailing separator as written by some older versions
    account.setValue(QLatin1String("statementBalanceHistory"), QLatin1String("2024-01-03:222/1;2024-01-04:-179/1;"));

    accountHistoriesFromPairs(account);

    const auto reconciliations = account.reconciliationHistory();
    QCOMPARE(reconciliations.count(), 2);
    QVERIFY(reconciliations.value(QDate(2024, 1, 1)) == MyMoneyMoney(-123, 1));
    QVERIFY(reconciliations.value(QDate(2024, 1, 2)) == MyMoneyMoney(321, 1));

    const auto statements = account.statementBalanceHistory();
    QCOMPARE(statements.count(), 2);
    QVERIFY(statements.value(QDate(2024, 1, 3)) == MyMoneyMoney(222, 1));
    QVERIFY(statements.value(QDate(2024, 1, 4)) == MyMoneyMoney(-179, 1));

    // the pairs are removed, all other pairs stay
    QVERIFY(!account.pairs().contains(QLatin1String("reconciliationHistory")));
    QVERIFY(!account.pairs().contains(QLatin1String("statementBalanceHistory")));
    QCOMPARE(account.value(QLatin1String("lastStatementBalance")), QLatin1String("-179/1"));
}

void SqlHistoryKvpTest::testFromPairsKeepsInvalidEntries()
{
    MyMoneyAccount account;
    account.setValue(QLatin1String("statementBalanceHistory"), QLatin1String("2024-01-03:222/1;garbage;2024-13-45:1/1;2024-01-05:abc;2024-01-06:5/1"));

    accountHistoriesFromPairs(account);

    // the valid entries are moved ...
    const auto statements = account.statementBalanceHistory();
    QCOMPARE(statements.count(), 2);
    QVERIFY(statements.value(QDate(2024, 1, 3)) == MyMoneyMoney(222, 1));
    QVERIFY(statements.value(QDate(2024, 1, 6)) == MyMoneyMoney(5, 1));

    // ... the others stay where they are
    QCOMPARE(account.value(QLatin1String("statementBalanceHistory")), QLatin1String("garbage;2024-13-45:1/1;2024-01-05:abc"));

    // and are written back so they don't get lost
    const auto pairs = accountPairsForStorage(account);
    QCOMPARE(pairs.value(QLatin1String("statementBalanceHistory")),
             QLatin1String("2024-01-03:222/1;2024-01-06:5/1;garbage;2024-13-45:1/1;2024-01-05:abc"));
}

void SqlHistoryKvpTest::testRoundTrip()
{
    MyMoneyAccount source;
    source.setValue(QLatin1String("iban"), QLatin1String("IBAN"));
    QVERIFY(source.addReconciliation(QDate(2024, 1, 1), MyMoneyMoney(-123, 1)));
    QVERIFY(source.addStatementBalance(QDate(2024, 1, 3), MyMoneyMoney(222, 1)));
    QVERIFY(source.addStatementBalance(QDate(2024, 1, 4), MyMoneyMoney(-179, 1)));

    // this is what is stored in the database and what is read from it
    MyMoneyAccount target;
    target.setPairs(accountPairsForStorage(source));
    accountHistoriesFromPairs(target);

    QVERIFY(target.reconciliationHistory() == source.reconciliationHistory());
    QVERIFY(target.statementBalanceHistory() == source.statementBalanceHistory());
    QCOMPARE(target.pairs().count(), 1);
    QCOMPARE(target.value(QLatin1String("iban")), QLatin1String("IBAN"));
}

void SqlHistoryKvpTest::testStatementBalanceTransactionId()
{
    MyMoneyAccount source;
    QVERIFY(source.addStatementBalance(QDate(2024, 1, 3), MyMoneyMoney(222, 1)));
    QVERIFY(source.addStatementBalance(QDate(2024, 1, 4), MyMoneyMoney(-179, 1), QLatin1String("T000000000000000012")));
    QVERIFY(source.addStatementBalance(QDate(2024, 1, 5), MyMoneyMoney(5, 1), MyMoneyAccount::statementBalanceWithoutTransaction()));

    const auto pairs = accountPairsForStorage(source);
    QCOMPARE(pairs.value(QLatin1String("statementBalanceHistory")),
             QLatin1String("2024-01-03:222/1;2024-01-04:-179/1:T000000000000000012;2024-01-05:5/1:-"));

    MyMoneyAccount target;
    target.setPairs(pairs);
    accountHistoriesFromPairs(target);
    QVERIFY(target.statementBalanceHistory() == source.statementBalanceHistory());
    QVERIFY(target.statementBalanceTransactionIds() == source.statementBalanceTransactionIds());
    QVERIFY(target.pairs().isEmpty());

    // an entry with a malformed transaction id is not lost
    MyMoneyAccount broken;
    broken.setValue(QLatin1String("statementBalanceHistory"), QLatin1String("2024-01-03:222/1:T 1;2024-01-04:1/1:T1:T2"));
    accountHistoriesFromPairs(broken);
    QVERIFY(broken.statementBalanceHistory().isEmpty());
    QCOMPARE(broken.value(QLatin1String("statementBalanceHistory")), QLatin1String("2024-01-03:222/1:T 1;2024-01-04:1/1:T1:T2"));
}
