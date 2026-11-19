<?php
// script.php: CGI echo/test script for the webserv test page.
// Query switches: status=CODE header=1 cookie=1|clear sleep=N big=BYTES empty=1 fail=1

set_time_limit(0);

$method = $_SERVER['REQUEST_METHOD'] ?? 'GET';
$q = $_GET;

if (!in_array($method, ['GET', 'POST', 'DELETE'], true)) {
    header('Status: 405 Method Not Allowed');
    header('Allow: GET, POST, DELETE');
    header('Content-Type: text/plain');
    echo "405 method not allowed\n";
    exit;
}

if (isset($q['sleep'])) {
    sleep(max(0, (int)$q['sleep']));
}

if (isset($q['fail'])) {
    exit(1);                       // non-zero exit: the server should answer 500
}

if (isset($q['empty'])) {          // no output at all: the server should answer 502/500
    if (function_exists('posix_kill'))
        posix_kill(posix_getpid(), 9);
    exit(0);
}

if (isset($q['big'])) {            // exactly N bytes of 'a', text/plain
    header('Content-Type: text/plain');
    $n = max(0, (int)$q['big']);
    while ($n > 0) {
        $c = min($n, 65536);
        echo str_repeat('a', $c);
        $n -= $c;
    }
    exit;
}

if (isset($q['status'])) {
    $code = (int)$q['status'];
    $reasons = [200 => 'OK', 201 => 'Created', 204 => 'No Content', 301 => 'Moved Permanently',
                400 => 'Bad Request', 403 => 'Forbidden', 404 => 'Not Found',
                500 => 'Internal Server Error', 502 => 'Bad Gateway'];
    header('Status: ' . $code . ' ' . ($reasons[$code] ?? 'Custom'));
}

if (isset($q['header'])) {
    header('X-Test: from-php');
}

if (isset($q['cookie'])) {
    if ($q['cookie'] === 'clear')
        header('Set-Cookie: session=; Path=/; Max-Age=0; HttpOnly');
    else
        header('Set-Cookie: session=abc123; Path=/; HttpOnly');
}

$raw = file_get_contents('php://input');   // empty for multipart in php-cgi (use $_FILES)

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
