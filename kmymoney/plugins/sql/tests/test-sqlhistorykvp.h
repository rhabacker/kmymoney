/*
    SPDX-FileCopyrightText: 2026 Ralf Habacker <ralf.habacker@freenet.de>
    SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef SQLHISTORYKVP_TEST_H
#define SQLHISTORYKVP_TEST_H

#include <QObject>

/**
 * Tests the (de)serialization of the reconciliation and statement
 * balance history to and from the key value pairs of an account,
 * which is done by the sql plugin.
 */
class SqlHistoryKvpTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void testToPairs();
    void testToPairsWithoutHistory();
    void testFromPairs();
    void testFromPairsKeepsInvalidEntries();
    void testRoundTrip();
    void testStatementBalanceTransactionId();
};

#endif // SQLHISTORYKVP_TEST_H
