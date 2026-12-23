<?php

function assertTrue($condition, $message) {
    if (!$condition) {
        fwrite(STDERR, "FAIL: ".$message."\n");
        exit(1);
    }
    echo "PASS: ".$message."\n";
}

$root = dirname(__DIR__);
$basics = $root.'/server/simon/03/misc/basics.php';

if (!file_exists($basics)) {
    fwrite(STDERR, "FAIL: missing ".$basics."\n");
    exit(1);
}

define('AUTARC_TMP', sys_get_temp_dir().'/');
$NETWORK_PASSWORDS = array('TestNetwork' => 'TestPassword');

require $basics;

assertTrue(mac_format(array('90','a2','da','00','46','9f')) === '90:A2:DA:00:46:9F',
    'MAC formatting with array input');
assertTrue(mac_format('90:a2:da:00:46:9f') === '90:A2:DA:00:46:9F',
    'MAC formatting with string input');
if (function_exists('normalize_mac_address')) {
    assertTrue(normalize_mac_address(' 90:a2:da:00:46:9f ') === '90:A2:DA:00:46:9F',
        'MAC address normalization');
    assertTrue(normalize_mac_address('not-a-mac') === false,
        'Invalid MAC addresses are rejected');
}

if (function_exists('normalize_device_name')) {
    assertTrue(normalize_device_name(' Living Room PC ') === 'Living Room PC',
        'Device name normalization');
    assertTrue(normalize_device_name('') === false,
        'Empty device names are rejected');
    assertTrue(normalize_device_name(str_repeat('x', 65)) === false,
        'Overlong device names are rejected');
}

if (function_exists('network_password_is_valid')) {
    assertTrue(network_password_is_valid('TestNetwork', 'TestPassword'),
        'Configured network password is accepted');
    assertTrue(!network_password_is_valid('TestNetwork', 'wrong'),
        'Wrong network password is rejected');
    assertTrue(!network_password_is_valid('UnknownNetwork', 'TestPassword'),
        'Unknown networks are rejected');
    $redacted = redact_sensitive_request_data(
        '{"network_password":"TestPassword","network_name":"TestNetwork"}',
        array('password' => 'TestPassword')
    );
    assertTrue(strpos($redacted['body'], 'TestPassword') === false &&
               strpos($redacted['body'], '[redacted]') !== false &&
               $redacted['params']['password'] === '[redacted]',
        'Request logging redacts configured network passwords');
}
