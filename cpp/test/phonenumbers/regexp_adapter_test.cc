// Copyright (C) 2011 The Libphonenumber Authors
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// Author: George Yakovlev
//         Philippe Liard

#include "phonenumbers/regexp_adapter.h"

#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "phonenumbers/base/memory/scoped_ptr.h"
#include "phonenumbers/stl_util.h"
#include "phonenumbers/stringutil.h"

#ifdef I18N_PHONENUMBERS_USE_RE2
#include "phonenumbers/regexp_adapter_re2.h"
#else
#include "phonenumbers/regexp_adapter_icu.h"
#endif  // I18N_PHONENUMBERS_USE_RE2

namespace i18n {
namespace phonenumbers {

using std::vector;

// Structure that contains the attributes used to test an implementation of the
// regexp adapter.
struct RegExpTestContext {
  explicit RegExpTestContext(const string& name,
                             const AbstractRegExpFactory* factory)
      : name(name),
        factory(factory),
        digits(factory->CreateRegExp("\\d+")),
        parentheses_digits(factory->CreateRegExp("\\((\\d+)\\)")),
        single_digit(factory->CreateRegExp("\\d")),
        two_digit_groups(factory->CreateRegExp("(\\d+)-(\\d+)")),
        six_digit_groups(factory->CreateRegExp(
            "(\\d+)-(\\d+)-(\\d+)-(\\d+)-(\\d+)-(\\d+)")) {}

  const string name;
  const scoped_ptr<const AbstractRegExpFactory> factory;
  const scoped_ptr<const RegExp> digits;
  const scoped_ptr<const RegExp> parentheses_digits;
  const scoped_ptr<const RegExp> single_digit;
  const scoped_ptr<const RegExp> two_digit_groups;
  const scoped_ptr<const RegExp> six_digit_groups;
};

class RegExpAdapterTest : public testing::Test {
 protected:
  RegExpAdapterTest() {
#ifdef I18N_PHONENUMBERS_USE_RE2
    contexts_.push_back(
        new RegExpTestContext("RE2", new RE2RegExpFactory()));
#else
    contexts_.push_back(
        new RegExpTestContext("ICU Regex", new ICURegExpFactory()));
#endif  // I18N_PHONENUMBERS_USE_RE2
  }

  ~RegExpAdapterTest() { gtl::STLDeleteElements(&contexts_); }

  static string ErrorMessage(const RegExpTestContext& context) {
    return StrCat("Test failed with ", context.name, " implementation.");
  }

  typedef vector<const RegExpTestContext*>::const_iterator TestContextIterator;
  vector<const RegExpTestContext*> contexts_;
};

TEST_F(RegExpAdapterTest, TestConsumeNoMatch) {
  for (vector<const RegExpTestContext*>::const_iterator it = contexts_.begin();
       it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const scoped_ptr<RegExpInput> input(
        context.factory->CreateInput("+1-123-456-789"));

    // When 'true' is passed to Consume(), the match occurs from the beginning
    // of the input.
    ASSERT_FALSE(context.digits->Consume(
         input.get(), true, NULL, NULL, NULL, NULL, NULL, NULL))
         << ErrorMessage(context);
    ASSERT_EQ("+1-123-456-789", input->ToString()) << ErrorMessage(context);

    string res1;
    ASSERT_FALSE(context.parentheses_digits->Consume(
        input.get(), true, &res1, NULL, NULL, NULL, NULL, NULL))
        << ErrorMessage(context);
    ASSERT_EQ("+1-123-456-789", input->ToString()) << ErrorMessage(context);
    ASSERT_EQ("", res1) << ErrorMessage(context);
  }
}


TEST_F(RegExpAdapterTest, TestConsumeWithNull) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const AbstractRegExpFactory& factory = *context.factory;
    const scoped_ptr<RegExpInput> input(factory.CreateInput("+123"));
    const scoped_ptr<const RegExp> plus_sign(factory.CreateRegExp("(\\+)"));

    ASSERT_TRUE(plus_sign->Consume(input.get(), true, NULL, NULL, NULL, NULL,
                                   NULL, NULL))
        << ErrorMessage(context);
    ASSERT_EQ("123", input->ToString()) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestConsumeRetainsMatches) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const scoped_ptr<RegExpInput> input(
        context.factory->CreateInput("1-123-456-789"));

    string res1, res2;
    ASSERT_TRUE(context.two_digit_groups->Consume(
        input.get(), true, &res1, &res2, NULL, NULL, NULL, NULL))
        << ErrorMessage(context);
    ASSERT_EQ("-456-789", input->ToString()) << ErrorMessage(context);
    ASSERT_EQ("1", res1) << ErrorMessage(context);
    ASSERT_EQ("123", res2) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestFindAndConsume) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const scoped_ptr<RegExpInput> input(
        context.factory->CreateInput("+1-123-456-789"));
    const scoped_ptr<RegExpInput> input_with_six_digit_groups(
        context.factory->CreateInput("111-222-333-444-555-666"));

    // When 'false' is passed to Consume(), the match can occur from any place
    // in the input.
    ASSERT_TRUE(context.digits->Consume(input.get(), false, NULL, NULL, NULL,
                                        NULL, NULL, NULL))
        << ErrorMessage(context);
    ASSERT_EQ("-123-456-789", input->ToString()) << ErrorMessage(context);

    ASSERT_TRUE(context.digits->Consume(input.get(), false, NULL, NULL, NULL,
                                        NULL, NULL, NULL))
        << ErrorMessage(context);
    ASSERT_EQ("-456-789", input->ToString()) << ErrorMessage(context);

    ASSERT_FALSE(context.parentheses_digits->Consume(
        input.get(), false, NULL, NULL, NULL, NULL, NULL, NULL))
        << ErrorMessage(context);
    ASSERT_EQ("-456-789", input->ToString()) << ErrorMessage(context);

    string res1, res2;
    ASSERT_TRUE(context.two_digit_groups->Consume(
        input.get(), false, &res1, &res2, NULL, NULL, NULL, NULL))
        << ErrorMessage(context);
    printf("previous input: %s", input.get()->ToString().c_str());
    ASSERT_EQ("", input->ToString()) << ErrorMessage(context);
    ASSERT_EQ("456", res1) << ErrorMessage(context);
    ASSERT_EQ("789", res2) << ErrorMessage(context);

    // Testing maximum no of substrings that can be matched presently, six.
    string mat1, mat2, res3, res4, res5, res6;
    ASSERT_TRUE(context.six_digit_groups->Consume(
        input_with_six_digit_groups.get(), false, &mat1, &mat2, &res3, &res4,
        &res5, &res6))
        << ErrorMessage(context);
    printf("Present input: %s",
           input_with_six_digit_groups.get()->ToString().c_str());
    ASSERT_EQ("", input_with_six_digit_groups->ToString())
        << ErrorMessage(context);
    ASSERT_EQ("111", mat1) << ErrorMessage(context);
    ASSERT_EQ("222", mat2) << ErrorMessage(context);
    ASSERT_EQ("333", res3) << ErrorMessage(context);
    ASSERT_EQ("444", res4) << ErrorMessage(context);
    ASSERT_EQ("555", res5) << ErrorMessage(context);
    ASSERT_EQ("666", res6) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestPartialMatch) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const AbstractRegExpFactory& factory = *context.factory;
    const scoped_ptr<const RegExp> reg_exp(factory.CreateRegExp("([\\da-z]+)"));
    string matched;

    EXPECT_TRUE(reg_exp->PartialMatch("12345af", &matched))
        << ErrorMessage(context);
    EXPECT_EQ("12345af", matched) << ErrorMessage(context);

    EXPECT_TRUE(reg_exp->PartialMatch("12345af", NULL))
        << ErrorMessage(context);

    EXPECT_TRUE(reg_exp->PartialMatch("[12]", &matched))
        << ErrorMessage(context);
    EXPECT_EQ("12", matched) << ErrorMessage(context);

    matched.clear();
    EXPECT_FALSE(reg_exp->PartialMatch("[]", &matched))
        << ErrorMessage(context);
    EXPECT_EQ("", matched) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestRepeatedUseOfSameRegExp) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const RegExp& reg_exp = *context.parentheses_digits;
    string matched;

    // Inputs of different lengths, with a failed match in between, must not
    // leak state from one call to the next.
    EXPECT_TRUE(reg_exp.PartialMatch("a (1234567) b", &matched))
        << ErrorMessage(context);
    EXPECT_EQ("1234567", matched) << ErrorMessage(context);
    EXPECT_FALSE(reg_exp.PartialMatch("(x)", &matched))
        << ErrorMessage(context);
    EXPECT_TRUE(reg_exp.PartialMatch("(1)", &matched)) << ErrorMessage(context);
    EXPECT_EQ("1", matched) << ErrorMessage(context);

    scoped_ptr<RegExpInput> input(context.factory->CreateInput("(1)(22)x(3)"));
    EXPECT_TRUE(reg_exp.Consume(input.get(), true, &matched, NULL, NULL, NULL,
                                NULL, NULL))
        << ErrorMessage(context);
    EXPECT_EQ("1", matched) << ErrorMessage(context);
    EXPECT_TRUE(reg_exp.Consume(input.get(), true, &matched, NULL, NULL, NULL,
                                NULL, NULL))
        << ErrorMessage(context);
    EXPECT_EQ("22", matched) << ErrorMessage(context);
    EXPECT_FALSE(reg_exp.Consume(input.get(), true, &matched, NULL, NULL, NULL,
                                 NULL, NULL))
        << ErrorMessage(context);
    EXPECT_TRUE(reg_exp.Consume(input.get(), false, &matched, NULL, NULL, NULL,
                                NULL, NULL))
        << ErrorMessage(context);
    EXPECT_EQ("3", matched) << ErrorMessage(context);

    string replaced = "(1)(2)";
    EXPECT_TRUE(reg_exp.GlobalReplace(&replaced, "x")) << ErrorMessage(context);
    EXPECT_EQ("xx", replaced) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestConcurrentUseOfSameRegExp) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const RegExp& reg_exp = *context.parentheses_digits;
    const int kThreads = 8;
    const int kIterations = 2000;
    int failures[kThreads] = {};

    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
      threads.push_back(std::thread([&reg_exp, &context, &failures, t]() {
        const string digits = StrCat(t, t * 7, t * 13);
        for (int i = 0; i < kIterations; ++i) {
          string matched;
          if (!reg_exp.PartialMatch(StrCat("x(", digits, ")y"), &matched) ||
              matched != digits) {
            ++failures[t];
          }
          scoped_ptr<RegExpInput> input(
              context.factory->CreateInput(StrCat("(", digits, ")")));
          if (!reg_exp.Consume(input.get(), true, &matched, NULL, NULL, NULL,
                               NULL, NULL) ||
              matched != digits) {
            ++failures[t];
          }
        }
      }));
    }
    for (std::thread& thread : threads) {
      thread.join();
    }
    for (int t = 0; t < kThreads; ++t) {
      EXPECT_EQ(0, failures[t]) << ErrorMessage(context);
    }
  }
}

TEST_F(RegExpAdapterTest, TestFullMatch) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const AbstractRegExpFactory& factory = *context.factory;
    const scoped_ptr<const RegExp> reg_exp(factory.CreateRegExp("([\\da-z]+)"));
    string matched;

    EXPECT_TRUE(reg_exp->FullMatch("12345af", &matched))
        << ErrorMessage(context);
    EXPECT_EQ("12345af", matched) << ErrorMessage(context);

    EXPECT_TRUE(reg_exp->FullMatch("12345af", NULL)) << ErrorMessage(context);

    matched.clear();
    EXPECT_FALSE(reg_exp->FullMatch("[12]", &matched)) << ErrorMessage(context);
    EXPECT_EQ("", matched) << ErrorMessage(context);

    matched.clear();
    EXPECT_FALSE(reg_exp->FullMatch("[]", &matched)) << ErrorMessage(context);
    EXPECT_EQ("", matched) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestReplace) {
  for (vector<const RegExpTestContext*>::const_iterator it = contexts_.begin();
       it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    string input("123-4567 ");

    ASSERT_TRUE(context.single_digit->Replace(&input, "+"))
        << ErrorMessage(context);
    ASSERT_EQ("+23-4567 ", input) << ErrorMessage(context);

    ASSERT_TRUE(context.single_digit->Replace(&input, "+"))
        << ErrorMessage(context);
    ASSERT_EQ("++3-4567 ", input) << ErrorMessage(context);

    const scoped_ptr<const RegExp> single_letter(
        context.factory->CreateRegExp("[a-z]"));
    ASSERT_FALSE(single_letter->Replace(&input, "+")) << ErrorMessage(context);
    ASSERT_EQ("++3-4567 ", input) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestReplaceWithGroup) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;

    // Make sure referencing groups in the regexp in the replacement string
    // works. $[0-9] notation is used.
    string input = "123-4567 abc";
    ASSERT_TRUE(context.two_digit_groups->Replace(&input, "$2"))
        << ErrorMessage(context);
    ASSERT_EQ("4567 abc", input) << ErrorMessage(context);

    input = "123-4567";
    ASSERT_TRUE(context.two_digit_groups->Replace(&input, "$1"))
        << ErrorMessage(context);
    ASSERT_EQ("123", input) << ErrorMessage(context);

    input = "123-4567";
    ASSERT_TRUE(context.two_digit_groups->Replace(&input, "$2"))
        << ErrorMessage(context);
    ASSERT_EQ("4567", input) << ErrorMessage(context);

    input = "123-4567";
    ASSERT_TRUE(context.two_digit_groups->Replace(&input, "$1 $2"))
        << ErrorMessage(context);
    ASSERT_EQ("123 4567", input) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestReplaceWithDollarSign) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;

    // Make sure '$' can be used in the replacement string when escaped.
    string input = "123-4567";
    ASSERT_TRUE(context.two_digit_groups->Replace(&input, "\\$1 \\$2"))
        << ErrorMessage(context);

    ASSERT_EQ("$1 $2", input) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestGlobalReplace) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;

    string input("123-4567 ");

    ASSERT_TRUE(context.single_digit->GlobalReplace(&input, "*"))
        << ErrorMessage(context);
    ASSERT_EQ("***-**** ", input) << ErrorMessage(context);

    ASSERT_FALSE(context.single_digit->GlobalReplace(&input, "*"))
        << ErrorMessage(context);
    ASSERT_EQ("***-**** ", input) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestGlobalReplaceIsAllOrNothing) {
  // The second match is long enough to exhaust ICU's default backtracking stack
  // limit after the first match has already been replaced.
  const string original = "ac" + string(1000000, 'a') + "c";
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const scoped_ptr<const RegExp> reg_exp(
        context.factory->CreateRegExp("(a)*c"));
    string input = original;

    // RE2 has no such limit and replaces both matches. The strings are compared
    // with EXPECT_TRUE to keep a megabyte out of the failure message.
    if (reg_exp->GlobalReplace(&input, "x")) {
      EXPECT_TRUE(input == "xx") << ErrorMessage(context);
    } else {
      EXPECT_TRUE(input == original) << ErrorMessage(context);
    }
  }
}

TEST_F(RegExpAdapterTest, TestUtf8) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const AbstractRegExpFactory& factory = *context.factory;

    const scoped_ptr<const RegExp> reg_exp(factory.CreateRegExp(
        "\xE2\x84\xA1\xE2\x8A\x8F([\xCE\xB1-\xCF\x89]*)\xE2\x8A\x90"
        /* "℡⊏([α-ω]*)⊐" */));
    string matched;

    EXPECT_FALSE(reg_exp->Match(
        "\xE2\x84\xA1\xE2\x8A\x8F" "123\xE2\x8A\x90" /* "℡⊏123⊐" */, true,
        &matched)) << ErrorMessage(context);
    EXPECT_TRUE(reg_exp->Match(
        "\xE2\x84\xA1\xE2\x8A\x8F\xCE\xB1\xCE\xB2\xE2\x8A\x90"
        /* "℡⊏αβ⊐" */, true, &matched)) << ErrorMessage(context);

    EXPECT_EQ("\xCE\xB1\xCE\xB2" /* "αβ" */, matched) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestLengthWithMultibyteUtf8) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    // "aé1€2😀3": 1-byte, 2-byte, 3-byte and 4-byte (surrogate pair in UTF-16)
    // characters, 13 bytes in total.
    const scoped_ptr<RegExpInput> input(context.factory->CreateInput(
        "a\xC3\xA9" "1\xE2\x82\xAC" "2\xF0\x9F\x98\x80" "3"));
    EXPECT_EQ(13U, input->Length()) << ErrorMessage(context);
    EXPECT_EQ(input->ToString().length(), input->Length())
        << ErrorMessage(context);

    // A failed match doesn't change the length.
    EXPECT_FALSE(context.single_digit->Consume(input.get()))
        << ErrorMessage(context);
    EXPECT_EQ(13U, input->Length()) << ErrorMessage(context);

    // A successful anchored match consumes "aé".
    const scoped_ptr<const RegExp> leading_letters(
        context.factory->CreateRegExp("a\xC3\xA9"));
    ASSERT_TRUE(leading_letters->Consume(input.get())) << ErrorMessage(context);
    EXPECT_EQ(10U, input->Length()) << ErrorMessage(context);  // "1€2😀3"
    EXPECT_EQ(input->ToString().length(), input->Length())
        << ErrorMessage(context);

    const size_t expected_lengths[] = {
        9,  // "€2😀3"
        5,  // "😀3"
        0,  // ""
    };
    for (size_t i = 0; i < arraysize(expected_lengths); ++i) {
      ASSERT_TRUE(context.single_digit->FindAndConsume(input.get(), NULL))
          << ErrorMessage(context);
      EXPECT_EQ(expected_lengths[i], input->Length()) << ErrorMessage(context);
      EXPECT_EQ(input->ToString().length(), input->Length())
          << ErrorMessage(context);
    }
    EXPECT_FALSE(context.single_digit->FindAndConsume(input.get(), NULL))
        << ErrorMessage(context);
    EXPECT_EQ(0U, input->Length()) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestLengthOfEmptyInput) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const scoped_ptr<RegExpInput> input(context.factory->CreateInput(""));
    EXPECT_EQ(0U, input->Length()) << ErrorMessage(context);
  }
}

TEST_F(RegExpAdapterTest, TestLengthMatchesToStringForInvalidUtf8) {
  for (TestContextIterator it = contexts_.begin(); it != contexts_.end();
       ++it) {
    const RegExpTestContext& context = **it;
    const scoped_ptr<RegExpInput> input(
        context.factory->CreateInput("\xFF" "1\xC3" "2"));
    EXPECT_EQ(input->ToString().length(), input->Length())
        << ErrorMessage(context);
    ASSERT_TRUE(context.single_digit->FindAndConsume(input.get(), NULL))
        << ErrorMessage(context);
    EXPECT_EQ(input->ToString().length(), input->Length())
        << ErrorMessage(context);
  }
}

}  // namespace phonenumbers
}  // namespace i18n
