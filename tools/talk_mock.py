"""Stands in for OpenRouter in the test of npc_talk.inc: python talk_mock.py [port]. Every request is written to talk_mock.log."""
import base64, http.server, json, math, struct, sys, time

class H(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'
    def log_message(self, *a): pass
    def chunk(self, b):
        self.wfile.write(b'%x\r\n' % len(b) + b + b'\r\n'); self.wfile.flush()
    def do_GET(self):
        b = b'{"data":{"total_cost":0.002}}'
        self.send_response(200); self.send_header('Content-Length', str(len(b))); self.end_headers(); self.wfile.write(b)
    def do_POST(self):
        q = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        with open('talk_mock.log', 'a', encoding='utf-8') as f:
            f.write(json.dumps({'path': self.path, 'auth': self.headers['Authorization'], 'body': {**q, 'input_audio': len(base64.b64decode(q['input_audio']['data']))} if 'input_audio' in q else q}, ensure_ascii=False) + '\n')
        if self.headers['Authorization'] != 'Bearer test':
            b = b'{"error":{"message":"no"}}'
            self.send_response(401); self.send_header('Content-Length', str(len(b))); self.end_headers(); self.wfile.write(b); return
        if 'plugins' in q:
            day = time.strftime('%Y-%m-%d'); k = 'ulice' in q['messages'][1]['content']; u = 'https://example.org/a' if k else 'https://example.org/b'
            n = [{'text': 'Od jutra ulica Dobra jest zamknięta.' if k else 'Bulwary mają nowe ławki.', 'date': day, 'url': u + '/?utm=1', 'who': ['marek', 'halina']},
                 {'text': 'Zmyślona wiadomość.', 'date': day, 'url': 'https://example.org/none', 'who': ['halina']}, {'text': 'Stara wiadomość.', 'date': '2020-01-01', 'url': u, 'who': ['halina']}]
            b = json.dumps({'choices': [{'message': {'content': json.dumps({'news': n}), 'annotations': [{'type': 'url_citation', 'url_citation': {'url': u}}]}}], 'usage': {'cost': 0.008}}).encode()
            self.send_response(200); self.send_header('Content-Length', str(len(b))); self.end_headers(); self.wfile.write(b); return
        if self.path.endswith('/transcriptions') or not q.get('stream') and 'messages' in q:
            time.sleep(.15)
            r = {'text': 'Dzień dobry, jestem Franek. Widziała pani coś dziwnego?', 'usage': {'seconds': 1, 'cost': 0.0001}} if 'messages' not in q else \
                {'choices': [{'message': {'content': '{"notes":["Rozmówca ma na imię Franek."],"trust":1,"gossip":"Franek przyjechał z Gdańska i szuka zaginionej paczki."}'}}], 'usage': {'cost': 0.0002}}
            b = json.dumps(r).encode(); self.send_response(200); self.send_header('Content-Length', str(len(b))); self.end_headers(); self.wfile.write(b); return
        self.send_response(200); self.send_header('Transfer-Encoding', 'chunked'); self.send_header('X-Generation-Id', 'gen-tts-1'); self.end_headers()
        if 'messages' in q:
            s = q['messages'][0]['content']
            t = "I saw someone on the roof this morning. Do you want to see the picture? || Rano widziałam kogoś na dachu. Chcesz zobaczyć zdjęcie?" if 'Mów po angielsku' in s else \
                'Dzień dobry, panie Franku, miło pana poznać. Może innym razem opowiem więcej, dobrze?'
            time.sleep(.2)
            for i in range(0, len(t), 7):
                self.chunk(('data: ' + json.dumps({'choices': [{'delta': {'content': t[i:i+7]}}]}) + '\n\n').encode()); time.sleep(.01)
            self.chunk(b'data: {"choices":[],"usage":{"cost":0.0003}}\n\n')
            self.chunk(b'data: [DONE]\n\n')
        else:
            time.sleep(.2)
            for k in range(8):
                self.chunk(b''.join(struct.pack('<h', int(9000 * math.sin((k * 2400 + i) * .05))) for i in range(2400)) + b''); time.sleep(.02)
        self.wfile.write(b'0\r\n\r\n')

http.server.ThreadingHTTPServer(('127.0.0.1', int(sys.argv[1]) if len(sys.argv) > 1 else 8791), H).serve_forever()
