<?php

function mac_format($mac, $separator = ':', $uppercase = TRUE) {
    if (is_array($mac)) {
        $mac = implode($separator, $mac);
    } else {
        $mac = str_replace(array(':', '.', '-', '_', ' ', ','), $separator, $mac);
    }
    
    if ($uppercase) {
        $mac = strtoupper($mac);
	} else {
		$mac = strtolower($mac);
	}
    
    return $mac;
}


function ip_format($ip) {
	$ip = trim($ip);
	if (!filter_var($ip, FILTER_VALIDATE_IP) === false) {
		// ok
	} else {
		echo 'IP "'.$ip.'" malformed';
	}
	return $ip;
}

function network_password_is_valid($network_name, $password) {
    global $NETWORK_PASSWORDS;

    if (!is_string($network_name) ||
        !isset($NETWORK_PASSWORDS) ||
        !is_array($NETWORK_PASSWORDS) ||
        !array_key_exists($network_name, $NETWORK_PASSWORDS)) {
        return false;
    }

    $expected = $NETWORK_PASSWORDS[$network_name];
    if (!is_string($expected) || $expected === '' ||
        !is_string($password) || $password === '' ||
        strlen($expected) !== strlen($password)) {
        return false;
    }

    $difference = 0;
    for ($i = 0; $i < strlen($expected); $i++) {
        $difference |= ord($expected[$i]) ^ ord($password[$i]);
    }

    return $difference === 0;
}

function redact_sensitive_request_data($body, $params) {
    foreach ($params as $key => $value) {
        if (preg_match('/password|passwd|token|secret/i', $key)) {
            $params[$key] = '[redacted]';
        }
    }

    $json = json_decode($body);
    if (is_object($json) && property_exists($json, 'network_password')) {
        $json->network_password = '[redacted]';
        $body = json_encode($json);
    }

    return array('body' => $body, 'params' => $params);
}

function normalize_mac_address($mac) {
    if (!is_string($mac)) {
        return false;
    }
    $mac = strtoupper(trim($mac));
    if (!preg_match('/^(?:[0-9A-F]{2}:){5}[0-9A-F]{2}$/', $mac)) {
        return false;
    }
    return $mac;
}

function get_mac_vendor($mac) {
    $mac = normalize_mac_address($mac);
    if ($mac === false) {
        return null;
    }

    $cacheKey = str_replace(':', '', $mac);
    $cacheFile = AUTARC_TMP.'vendor-'.$cacheKey.'.txt';
    $cacheLifetime = 30 * 24 * 60 * 60;

    if (is_readable($cacheFile) &&
        (time() - filemtime($cacheFile)) < $cacheLifetime) {
        $cached = trim(file_get_contents($cacheFile));
        return $cached === '' ? null : $cached;
    }

    $context = stream_context_create(array(
        'http' => array(
            'timeout' => 2,
            'user_agent' => 'Autarc-LAN-User-Stats'
        )
    ));
    $vendor = @file_get_contents(
        'https://api.macvendors.com/' . rawurlencode($mac),
        false,
        $context
    );

    if ($vendor === false) {
        return null;
    }

    $vendor = trim(preg_replace('/[\x00-\x1F\x7F]/', ' ', $vendor));
    if ($vendor === '' || strlen($vendor) > 128) {
        return null;
    }

    if (is_dir(AUTARC_TMP) && is_writable(AUTARC_TMP)) {
        @file_put_contents($cacheFile, $vendor, LOCK_EX);
    }

    return $vendor;
}

function normalize_device_name($name) {
    if (!is_string($name)) {
        return false;
    }
    $name = trim($name);
    if ($name === '' || strlen($name) > 64) {
        return false;
    }
    return $name;
}


function error($msg) {
    echo '<div style="border:1px solid red; color: red; margin: 5px; padding-left: 10px; border-radius: 3px">'.$msg.'</div>';
}


function db_check() {
    try {
        $DB = new PDO(DB_DNS, DB_USER, DB_PASS);
		$DB->setAttribute(PDO::ATTR_ERRMODE, PDO::ERRMODE_EXCEPTION);
    } catch (PDOException $e) {
        error('Connection failed: ' . $e->getMessage());
    }
}


function db_init($reset = FALSE) {
    global $DB;
    
    if ($reset OR !($DB instanceof PDO)) {
        return new PDO(DB_DNS, DB_USER, DB_PASS, array(PDO::MYSQL_ATTR_INIT_COMMAND => 'SET NAMES \'UTF8\''));
    }
    
    return $DB;
}


function return_json($data = NULL) {
	if (!headers_sent()) {
		header('Content-Type: application/json');
	}
	
	// TODO refactor
	if (json_encode(@json_decode($data)) == $data) {
		return $data;
	} else {
		if (PRETTY_JSON) {
			$json = json_encode($data, JSON_PRETTY_PRINT);
		} else {
			$json = json_encode($data);
		}
		return $json;
	}
}

