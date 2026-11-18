<?php
// CGI test script for webserv. Works with php-cgi.
// Echoes back what the server passed in (method, env, query, body, uploads).
//
// Extra query parameters to test your CGI handling:
//   ?status=404      reply with that status code
//   ?sleep=10        wait N seconds before answering (test your CGI timeout)
//   ?empty=1         print nothing at all (test invalid CGI output, expect 502/500)
//   ?fail=1          exit with code 1 and no output (test failed CGI)
//   ?header=1        add a custom header X-Test: from-php
//   ?big=N           output exactly N bytes of plain text (large output / chunked response)
//   ?cookie=1        send Set-Cookie: session=abc123 (HttpOnly); ?cookie=clear expires it

$method = $_SERVER['REQUEST_METHOD'] ?? 'UNKNOWN';

if (isset($_GET['empty'])) {
    exit(0);
}
if (isset($_GET['fail'])) {
    exit(1);
}
if (isset($_GET['sleep'])) {
    sleep((int) $_GET['sleep']);
}

if (isset($_GET['big'])) {
    header('Content-Type: text/plain');
    for ($n = (int) $_GET['big']; $n > 0; $n -= 8192) {
        echo str_repeat('x', min($n, 8192));
    }
    exit(0);
}
if (isset($_GET['cookie'])) {
    header($_GET['cookie'] === 'clear'
        ? 'Set-Cookie: session=; Path=/; Max-Age=0'
        : 'Set-Cookie: session=abc123; Path=/; HttpOnly');
}

$allowed = ['GET', 'POST', 'DELETE'];
$status = 200;

if (!in_array($method, $allowed, true)) {
    $status = 405;
    header('Allow: ' . implode(', ', $allowed));
}
if (isset($_GET['status'])) {
    $status = (int) $_GET['status'];
}
if (isset($_GET['header'])) {
    header('X-Test: from-php');
}

http_response_code($status);
header('Content-Type: application/json; charset=utf-8');

// Raw body, available for POST and DELETE (php://input is empty for multipart)
$raw = file_get_contents('php://input');

$files = [];
foreach ($_FILES as $field => $f) {
    $files[$field] = [
        'name'  => $f['name'],
        'type'  => $f['type'],
        'size'  => $f['size'],
        'error' => $f['error'],
    ];
}

// Only the CGI variables the server is supposed to provide
$cgiVars = [
    'REQUEST_METHOD', 'QUERY_STRING', 'CONTENT_TYPE', 'CONTENT_LENGTH',
    'SCRIPT_NAME', 'SCRIPT_FILENAME', 'PATH_INFO', 'PATH_TRANSLATED',
    'REQUEST_URI', 'SERVER_NAME', 'SERVER_PORT', 'SERVER_PROTOCOL',
    'SERVER_SOFTWARE', 'GATEWAY_INTERFACE', 'REMOTE_ADDR', 'REDIRECT_STATUS',
];
$env = [];
foreach ($cgiVars as $v) {
    $env[$v] = $_SERVER[$v] ?? null;
}

// HTTP_* variables = request headers forwarded by the server
$headers = [];
foreach ($_SERVER as $k => $v) {
    if (strpos($k, 'HTTP_') === 0) {
        $headers[$k] = $v;
    }
}

$response = [
    'method'      => $method,
    'status_sent' => $status,
    'query'       => $_GET,
    'form'        => $_POST,
    'files'       => $files,
    'body_length' => strlen($raw),
    'body_preview' => substr($raw, 0, 200),
    'cgi_env'     => $env,
    'http_headers' => $headers,
];

echo json_encode($response, JSON_PRETTY_PRINT | JSON_UNESCAPED_SLASHES);
