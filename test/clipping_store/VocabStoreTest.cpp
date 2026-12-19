#include <ClippingStore.h>
#include <HalStorage.h>
#include <VocabStore.h>
#include <gtest/gtest.h>

#include "util/DictionarySet.h"
#include "util/HtmlToPlainText.h"

// Storage tests use saved glosses, without opening dictionaries.
bool DictionarySet::lookupFirst(const char*, std::string&, std::string&) { return false; }
std::string htmlToPlainText(const std::string&, char) { return {}; }

namespace {
constexpr char BOOK[] = "/book.epub";
constexpr char LIST[] = "学习\tstudy\n词典\tdictionary\n";
const std::string path = ClippingStore::vocabPathForBook(BOOK);

std::string contents(const std::string& name) {
  const auto& bytes = fake::files.at(name)->bytes;
  return {bytes.begin(), bytes.end()};
}

TEST(VocabStore, FailedRewritePreservesOriginalAndIndex) {
  for (int fault = 0; fault < 6; ++fault) {
    SCOPED_TRACE(fault);
    fake::reset();
    fake::add(path, LIST);
    VocabStore store;
    store.setBook(BOOK);
    if (fault == 0) fake::failRead = 1;  // After finding the requested line.
    if (fault == 1) fake::failRead = 3;  // After copying the other line.
    if (fault == 2) fake::shortWrite = 2;
    if (fault == 3) fake::failClosePath = path + ".tmp";
    if (fault == 4) fake::failRename = 0;
    if (fault == 5) fake::failRename = 1;
    EXPECT_FALSE(store.removeAt(0));
    EXPECT_EQ(contents(path), LIST);
    EXPECT_FALSE(fake::files.contains(path + ".tmp"));
    EXPECT_TRUE(store.contains("学习"));
    EXPECT_TRUE(store.contains("词典"));
    EXPECT_TRUE(store.removeAt(0));
    EXPECT_EQ(contents(path), "词典\tdictionary\n");
    EXPECT_FALSE(store.contains("学习"));
    EXPECT_FALSE(fake::files.contains(path + ".bak"));
  }
}

TEST(VocabStore, DoesNotPublishPartialReadsOrTruncatedLines) {
  fake::reset();
  const std::string original = LIST + std::string(vocabText::MAX_LINE_BYTES + 1, 'x');
  fake::add(path, original);
  VocabStore store;
  fake::failRead = 1;
  store.setBook(BOOK);
  EXPECT_FALSE(store.hasBook());
  EXPECT_EQ(store.count(), 0u);
  store.setBook(BOOK);
  EXPECT_FALSE(store.removeAt(0));
  EXPECT_EQ(contents(path), original);
}

TEST(VocabStore, FailedReplacementAndRollbackCanRecoverOnReopen) {
  fake::reset();
  fake::add(path, LIST);
  VocabStore store;
  store.setBook(BOOK);
  fake::failRenameTo = path;
  EXPECT_FALSE(store.removeAt(0));
  EXPECT_FALSE(store.hasBook());
  EXPECT_FALSE(fake::files.contains(path));
  EXPECT_EQ(contents(path + ".bak"), LIST);
  fake::failRenameTo.clear();
  store.setBook(BOOK);
  EXPECT_EQ(store.count(), 2u);
  EXPECT_EQ(contents(path), LIST);
}

TEST(VocabStore, BackupBecomesVisibleAfterBookOpened) {
  fake::reset();
  VocabStore store;
  store.setBook(BOOK);
  fake::add(path + ".bak", LIST);
  EXPECT_EQ(store.add({"书", "book", ""}), VocabStore::AddResult::Failed);
  EXPECT_FALSE(fake::files.contains(path));
  store.setBook(BOOK);
  EXPECT_EQ(store.add({"书", "book", ""}), VocabStore::AddResult::Added);
  EXPECT_EQ(store.count(), 3u);
}

TEST(VocabStore, InterruptedSwapMustRecoverBeforeAppend) {
  fake::reset();
  fake::add(path + ".bak", LIST);
  fake::add(path + ".tmp", "学习\tstudy\n");
  VocabStore store;
  fake::failRename = 0;
  store.setBook(BOOK);
  EXPECT_FALSE(store.hasBook());
  EXPECT_EQ(store.add({"书", "book", ""}), VocabStore::AddResult::Failed);
  EXPECT_FALSE(fake::files.contains(path));
  EXPECT_EQ(contents(path + ".bak"), LIST);
  store.setBook(BOOK);
  EXPECT_EQ(store.count(), 2u);
  EXPECT_EQ(contents(path), LIST);
  EXPECT_TRUE(store.removeAt(1));
  EXPECT_EQ(contents(path), "学习\tstudy\n");
}

TEST(VocabStore, CompletedSwapWinsOverOldBackupEvenWhenEmpty) {
  fake::reset();
  fake::add(path + ".bak", LIST);
  fake::add(path, "词典\tdictionary\n");
  VocabStore store;
  store.setBook(BOOK);
  EXPECT_EQ(store.count(), 1u);
  EXPECT_TRUE(store.removeAt(0));
  fake::add(path + ".bak", LIST);
  store.setBook(BOOK);
  EXPECT_EQ(store.count(), 0u);
  EXPECT_EQ(contents(path), "");
}

TEST(VocabStore, BackupFollowsBookMoveAndDeletion) {
  fake::reset();
  fake::add(BOOK);
  fake::add(path + ".bak", LIST);
  ASSERT_TRUE(ClippingStore::moveBook(BOOK, "/moved.epub"));
  const auto moved = ClippingStore::vocabPathForBook("/moved.epub") + ".bak";
  EXPECT_EQ(contents(moved), LIST);
  EXPECT_TRUE(ClippingStore::deleteForFilePath("/moved.epub", "epub"));
  EXPECT_FALSE(fake::files.contains(moved));
}
}  // namespace
