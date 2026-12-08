<?php
// Flags: sleep=N fail=1 empty=1 big=N

set_time_limit(0);

$method = $_SERVER['REQUEST_METHOD'] ?? 'GET';
$q = $_GET;

if (isset($q['sleep'])) {
    sleep(max(0, (int)$q['sleep']));
}

if (isset($q['fail'])) {
    exit(1);
}

if (isset($q['empty'])) {
    exit(0);
}

if (isset($q['big'])) {
    header('Content-Type: text/plain');
    $n = max(0, (int)$q['big']);
    while ($n > 0) {
        $c = min($n, 65536);
        echo str_repeat('a', $c);
        $n -= $c;
    }
    exit;
}

$raw = file_get_contents('php://input');

$env = [];
foreach (['REQUEST_METHOD', 'QUERY_STRING', 'CONTENT_LENGTH', 'CONTENT_TYPE', 'SCRIPT_NAME',
          'SCRIPT_FILENAME', 'PATH_INFO', 'PATH_TRANSLATED', 'REQUEST_URI', 'SERVER_NAME',
          'SERVER_PORT', 'SERVER_PROTOCOL', 'SERVER_SOFTWARE', 'GATEWAY_INTERFACE',
          'REMOTE_ADDR', 'REDIRECT_STATUS'] as $k) {
    $v = getenv($k);
    $env[$k] = ($v === false) ? null : $v;
}

$headers = [];
foreach ($_SERVER as $k => $v) {
    if (strncmp($k, 'HTTP_', 5) === 0)
        $headers[$k] = $v;
}

$files = [];
foreach ($_FILES as $field => $f) {
    $files[$field] = ['name' => $f['name'], 'type' => $f['type'],
                      'size' => $f['size'], 'error' => $f['error']];
}

header('Content-Type: application/json');
echo json_encode([
    'method'       => $method,
    'query'        => $_GET,
    'form'         => $_POST,
    'files'        => $files,
    'body_length'  => strlen($raw),
    'cgi_env'      => $env,
    'http_headers' => $headers,
], JSON_UNESCAPED_SLASHES | JSON_PRETTY_PRINT), "\n";
