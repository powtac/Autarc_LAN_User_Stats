<?php

function legacy_avr_id_is_valid($avr_id) {
    return is_string($avr_id) &&
           preg_match('/\A[A-Za-z0-9_-]{1,20}\z/', $avr_id) === 1;
}

function legacy_avr_password_is_valid($avr_id, $password) {
    if (!legacy_avr_id_is_valid($avr_id) || !is_string($password) || $password === '') {
        return false;
    }

    $configured = getenv('AUTARC_LEGACY_AVR_PASSWORDS_JSON');
    $passwords = $configured === false ? false : json_decode($configured, true);
    if (!is_array($passwords) || !isset($passwords[$avr_id]) ||
        !is_string($passwords[$avr_id]) || $passwords[$avr_id] === '' ||
        strlen($passwords[$avr_id]) !== strlen($password)) {
        return false;
    }

    $difference = 0;
    for ($i = 0; $i < strlen($password); $i++) {
        $difference |= ord($passwords[$avr_id][$i]) ^ ord($password[$i]);
    }

    return $difference === 0;
}

function legacy_html_escape($value) {
    return htmlspecialchars((string) $value, ENT_QUOTES, 'UTF-8');
}
