"""Network-free checks for the host side of wget. Run python -m unittest test_web."""
import struct
import unittest
from unittest.mock import patch
import web_bridge as web


class WebTests(unittest.TestCase):
    def test_bad_urls(self):
        for url in ('file:///test', 'http://example.org/', 'https://user@example.org/',
                    'https://example.org:8080/', 'https://example.org/\nX-Test:123'):
            with self.subTest(url=url):
                self.assertEqual(web.fetch(url), (901, b''))

    def test_private_destination(self):
        with patch.object(web.socket, 'create_connection') as connect:
            for ip in ['127.0.0.1', '10.0.2.2', '169.254.169.254', '224.0.0.1']:
                with patch.object(web.socket, 'getaddrinfo', return_value=[(0,0,0,'',(ip,443))]):
                    self.assertEqual(web.fetch('https://example.org/'), (901, b''))
            connect.assert_not_called()

    def test_binary_frame(self):
        data = bytes(range(256))*256
        with patch.object(web, 'fetch', return_value=(200, data)):
            frame = web.respond('https://example.org/')
        self.assertEqual(struct.unpack('<4sII', frame[:12]), (b'AW01',65536,0xa2d79dc5))
        self.assertEqual(frame[12:],data)

    def test_error_frame(self):
        with patch.object(web, 'fetch', return_value=(404,b'')):
            self.assertEqual(web.respond('https://example.org/'),struct.pack('<4sII',b'AW01',0,404))
