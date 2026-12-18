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
import java.io.FilterOutputStream;
import java.io.IOException;
import java.io.OutputStream;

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
    String input = req.getParameter("geodata");
    resp.getOutputStream().print("<html><head>");
    resp.getOutputStream().print(
        "<meta http-equiv=\"content-type\" content=\"text/html; charset=UTF-8\"></head>");
    resp.getOutputStream().print("<body><pre>");
    writeCombinedGeoData(input == null ? "" : input, resp.getOutputStream());
    resp.getOutputStream().print("</pre></body></html>");
    resp.getOutputStream().flush();
  }

  /**
   * Combines the geocoding data read from {@code geoData} and writes the result to {@code out},
   * escaped so that it is safe to include in an HTML document. The descriptions are copied from
   * the input without being interpreted, so they are escaped on the way out rather than when the
   * input is parsed.
   */
  // @VisibleForTesting
  static void writeCombinedGeoData(String geoData, OutputStream out) throws IOException {
    new CombineGeoData(
        new ByteArrayInputStream(geoData.getBytes("UTF-8")),
        new HtmlEscapingOutputStream(out),
        "\n").run();
  }

  /**
   * An output stream which replaces the bytes that are special in HTML with the corresponding
   * character references. These bytes cannot occur inside a multi-byte UTF-8 sequence, so
   * escaping byte by byte gives the same result as escaping the decoded text.
   */
  private static final class HtmlEscapingOutputStream extends FilterOutputStream {
    HtmlEscapingOutputStream(OutputStream out) {
      super(out);
    }

    @Override
    public void write(int b) throws IOException {
      switch (b) {
        case '&':
          writeCharacterReference("&amp;");
          break;
        case '<':
          writeCharacterReference("&lt;");
          break;
        case '>':
          writeCharacterReference("&gt;");
          break;
        case '"':
          writeCharacterReference("&quot;");
          break;
        case '\'':
          writeCharacterReference("&#39;");
          break;
        default:
          out.write(b);
      }
    }

    private void writeCharacterReference(String reference) throws IOException {
      for (int i = 0; i < reference.length(); i++) {
        out.write(reference.charAt(i));
      }
    }
  }
}
