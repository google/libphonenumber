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

import static org.junit.Assert.assertEquals;

import org.junit.Test;

import java.io.ByteArrayOutputStream;
import java.io.IOException;

/**
 * Unit tests for CombineGeoDataServlet class.
 */
public class CombineGeoDataServletTest {
  @Test
  public void descriptionIsEscapedForHtml() throws IOException {
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    CombineGeoDataServlet.writeCombinedGeoData(
        "3|<script>alert('Paris & co')</script>", out);
    assertEquals(
        "3|&lt;script&gt;alert(&#39;Paris &amp; co&#39;)&lt;/script&gt;\n",
        out.toString("UTF-8"));
  }

  @Test
  public void descriptionWithoutSpecialCharactersIsUnchanged() throws IOException {
    ByteArrayOutputStream out = new ByteArrayOutputStream();
    CombineGeoDataServlet.writeCombinedGeoData("3|Saint Germain en Laye", out);
    assertEquals("3|Saint Germain en Laye\n", out.toString("UTF-8"));
  }
}
