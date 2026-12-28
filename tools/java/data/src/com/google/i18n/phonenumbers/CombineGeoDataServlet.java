/*
 * Copyright (C) 2011 The Libphonenumber Authors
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
 *
 * @author Philippe Liard
 */

package com.google.i18n.phonenumbers;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.PrintWriter;

import javax.servlet.http.HttpServlet;
import javax.servlet.http.HttpServletRequest;
import javax.servlet.http.HttpServletResponse;

/**
 * A servlet that invokes the geocoding data combination tool.
 */
public class CombineGeoDataServlet extends HttpServlet {
  @Override
  public void doPost(HttpServletRequest req, HttpServletResponse resp) throws IOException {
    resp.setContentType("text/html;charset=UTF-8");
    PrintWriter writer = resp.getWriter();
    writer.print(combineToHtml(req.getParameter("geodata")));
    writer.flush();
  }

  /**
   * Runs the combination tool over the posted geocoding data and wraps its output in an HTML page.
   * The descriptions come straight from the request, so they are escaped on the way in.
   */
  static String combineToHtml(String input) throws IOException {
    ByteArrayOutputStream combined = new ByteArrayOutputStream();
    new CombineGeoData(new ByteArrayInputStream(input.getBytes()), combined, "\n").run();
    return "<html><head>"
        + "<meta http-equiv=\"content-type\" content=\"text/html; charset=UTF-8\"></head>"
        + "<body><pre>"
        + escapeHtml(combined.toString())
        + "</pre></body></html>";
  }

  /** Escapes the characters that would otherwise be read as markup in the generated page. */
  private static String escapeHtml(String text) {
    StringBuilder escaped = new StringBuilder(text.length());
    for (int i = 0; i < text.length(); i++) {
      char c = text.charAt(i);
      switch (c) {
        case '&':
          escaped.append("&amp;");
          break;
        case '<':
          escaped.append("&lt;");
          break;
        case '>':
          escaped.append("&gt;");
          break;
        case '"':
          escaped.append("&quot;");
          break;
        case '\'':
          escaped.append("&#39;");
          break;
        default:
          escaped.append(c);
          break;
      }
    }
    return escaped.toString();
  }
}
