/*
 * Copyright (C) 2026 The Libphonenumber Authors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package com.google.i18n.phonenumbers;

import junit.framework.TestCase;

/**
 * Unit tests for {@link JSArrayBuilder}.
 */
public class JSArrayBuilderTest extends TestCase {

  public void testAppendEscapesBackslash() {
    JSArrayBuilder jsArrayBuilder = new JSArrayBuilder();
    jsArrayBuilder.beginArray().append("\\d{4}").endArray();
    assertEquals("[\"\\\\d{4}\"]\n", jsArrayBuilder.toString());
  }

  public void testAppendEscapesDoubleQuote() {
    JSArrayBuilder jsArrayBuilder = new JSArrayBuilder();
    jsArrayBuilder.beginArray().append("12\",alert(1),\"34").endArray();
    assertEquals("[\"12\\\",alert(1),\\\"34\"]\n", jsArrayBuilder.toString());
  }
}
