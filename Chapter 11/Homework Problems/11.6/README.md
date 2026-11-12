Exercise 11.6
==============

### ***Dificulty***: :star: :star:  

---

### ***Expected time***: ***20min*** :hourglass_flowing_sand:

---

### ***Question***:
1. Modify Tiny so that it echoes every request line and request header.  
2. Use your favorite browser to make a request to Tiny for static content. Capture the output from Tiny in a ﬁle.  
3. Inspect the output from Tiny to determine the version of HTTP your browser uses.  
4. Consult the HTTP/1.1 standard in RFC 2616 to determine the meaning of each header in the HTTP request from your browser. You can obtain RFC 2616 from www.rfc-editor.org/rfc.html.  

---  

### ***Answear***:  
1. [code](../common/tiny.c).  
2. [code](../common/tiny.c) and [output.txt](./output.txt).  
3. HTTP/1.1.  
4. 

User-Agent: Mozilla/5.0 (X11; Ubuntu; Linux x86_64; rv:159.0) Gecko/20100101 Firefox/159.0  

Information about the user agent originating the request. [RFC link](https://www.rfc-editor.org/info/rfc2616/#section-14.43).  

---  

Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8  

The Accept request-header fields can be used to specify certain media types which are acceptable for the response. [RFC link](https://www.rfc-editor.org/info/rfc2616/#section-14.1).  

---  

Accept-Language: en-US,en;q=0.9  

Restricts the set of natural languages that are prefered as a response to the request. [RFC link](https://www.rfc-editor.org/info/rfc2616/#section-14.4).  

---  

Accept-Encoding: gzip, deflate, br, zstd  

Restrict the content-codings that are acceptable in the response. [RFC link](https://www.rfc-editor.org/info/rfc2616/#section-14.3).  

---  

Connection: keep-alive  

The connection general-header field allows the sender to specify options that are desired for that particular connection and MUST NOT be communicated by proxies over further connection. [RDV link](https://www.rfc-editor.org/info/rfc2616/#section-14.10).  

---  

Cookie: g_state={"i_l":1,"i_ll":1786845817651,"i_e":{"enable_itp_optimization":24},"i_et":1786845817651,"i_b":"IRzCsvL2NIH/nCT/OtdDMvui6ApAqngRSAtvcPII+2M"}; NEXT_LOCALE=en  

Did not find in the RFC.  

---  

Upgrade-Insecure-Requests: 1  

Did not find in the RFC.  

---  

Sec-Fetch-Dest: document  

Did not find in the RFC.  

---  

Sec-Fetch-Mode: navigate  

Did not find in the RFC.  

---  

Sec-Fetch-Site: none  

Did not find in the RFC.  

---  

Sec-Fetch-User: ?1  

Did not find in the RFC.  

---  

Priority: u=0, i  

Did not find in the RFC.  
