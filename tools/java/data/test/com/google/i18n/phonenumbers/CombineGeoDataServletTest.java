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

import static org.junit.Assert.assertFalse;
import static org.junit.Assert.assertTrue;

import org.junit.Test;

import java.io.IOException;

/**
 * Unit tests for CombineGeoDataServlet class.
 */
public class CombineGeoDataServletTest {
  @Test
  public void plainDescriptionIsWrittenAsIs() throws IOException {
    assertTrue(CombineGeoDataServlet.combineToHtml("3|Paris").contains("3|Paris"));
  }

  @Test
  public void markupInDescriptionIsEscaped() throws IOException {
    String html = CombineGeoDataServlet.combineToHtml("3|<script>alert(1)</script>");
    assertTrue(html.contains("3|&lt;script&gt;alert(1)&lt;/script&gt;"));
    assertFalse(html.contains("<script>"));
  }

  @Test
  public void quotesAndAmpersandsInDescriptionAreEscaped() throws IOException {
    String html = CombineGeoDataServlet.combineToHtml("3|a\"b'c&d");
    assertTrue(html.contains("3|a&quot;b&#39;c&amp;d"));
  }
}
