<?php

require_once dirname(__FILE__).'/basics.php';
require_once dirname(__FILE__).'/mysql.php';
require_once dirname(__FILE__).'/legacy_security.php';

header('Content-Type: text/html; charset=utf-8');

$output = '<!DOCTYPE html>
<html>
    <head>
        <title>Autarc-Lan-User-Stat</title>
        <meta http-equiv="Content-Type" content="text/html; charset=UTF-8" />
        <link rel="icon" type="image/ico" href="http://lan-user.danit.de/favicon.ico" />
        <style type="text/css">
        <!--
        textarea{
            white-space:nowrap;
            overflow:scroll;
        }
        -->
        </style>
    </head>

    <body>';


$body = file_get_contents('php://input');
$JSON = json_decode($body, true);

$date = time();

if (isset($_GET['getAVR_ID'])) {
    header('HTTP/1.1 404 Not Found');
    exit;
}

if (isset($_GET['AVR_ID'])) {
    $requestedAVRId = $_GET['AVR_ID'];
    if (!legacy_avr_id_is_valid($requestedAVRId)) {
        header('HTTP/1.1 400 Bad Request');
        exit;
    }
    if (!isset($_SERVER['PHP_AUTH_USER'], $_SERVER['PHP_AUTH_PW']) ||
        $_SERVER['PHP_AUTH_USER'] !== $requestedAVRId ||
        !legacy_avr_password_is_valid($requestedAVRId, $_SERVER['PHP_AUTH_PW'])) {
        header('WWW-Authenticate: Basic realm="Autarc LAN User Stats"');
        header('HTTP/1.1 401 Unauthorized');
        exit;
    }
    $GET_AVR_ID = mysql_real_escape_string($requestedAVRId);

        $output .= 'Folgende Ger&aumlte sind online: <br /><br />';
        $output .= '<table border="0" width="50%">';
        $output .= '<tr><th>IP</th><th>MAC</th><th>Offline seit</th><th>Letzte &Uumlberpr&uumlfung: </th></tr>';
        $online_list = mysql_query("SELECT MAC, IP, time_offline, last_scan FROM Online_DB WHERE AVR_ID='".$GET_AVR_ID."' ORDER BY IP ASC");
        while ($row = mysql_fetch_assoc($online_list))
        {
            $timediff = $date - $row['time_offline'];
            $formattedMAC = legacy_html_escape(mac_format($row['MAC']));
            $output .= '<tr><td>'.legacy_html_escape($row['IP']).'</td><td><a href="https://www.coffer.com/mac_find/?string='.urlencode(mac_format($row['MAC'])).'" target="_blank">'.$formattedMAC.'</a></td><td>'.(date("j" , $timediff) - 1).' Tage '.(date("G" , $timediff) - 1).' h '.date("i" , $timediff).' min '.date("s" , $timediff)." sec</td><td>".date("Y-m-d - G:i" , $row['last_scan']).' Uhr</td></tr>';
        }
        $output .= '</table>';
	$output .= '<a href="https://github.com/powtac/Autarc_LAN_User_Stats/"><img style="position: absolute; top: 0; right: 0; border: 0;" src="https://camo.githubusercontent.com/a6677b08c955af8400f44c6298f40e7d19cc5b2d/68747470733a2f2f73332e616d617a6f6e6177732e636f6d2f6769746875622f726962626f6e732f666f726b6d655f72696768745f677261795f3664366436642e706e67" alt="Fork me on GitHub" data-canonical-src="https://s3.amazonaws.com/github/ribbons/forkme_right_gray_6d6d6d.png"></a>';
	$output .= '</body>
	</html>';
	echo $output;
	}



else if (isset($JSON["AVR_ID"])) {
	/* New online data */

	$avrId = isset($JSON['AVR_ID']) ? $JSON['AVR_ID'] : null;
	$avrPassword = isset($JSON['AVR_Password']) ? $JSON['AVR_Password'] : null;
	$ip = isset($JSON['IP']) ? $JSON['IP'] : null;
	$mac = isset($JSON['MAC']) ? $JSON['MAC'] : null;
	if (!legacy_avr_password_is_valid($avrId, $avrPassword)) {
		header('HTTP/1.1 401 Unauthorized');
		header('Content-Type: application/json');
		echo '{"error":"Unauthorized"}';
		exit;
	}
	if (!is_string($ip) || filter_var($ip, FILTER_VALIDATE_IP, FILTER_FLAG_IPV4) === false ||
	    !is_string($mac) || preg_match('/\A(?:[0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}\z/', $mac) !== 1) {
		header('HTTP/1.1 400 Bad Request');
		header('Content-Type: application/json');
		echo '{"error":"Invalid IP or MAC address"}';
		exit;
	}
	$AVR_ID = mysql_real_escape_string($avrId);
	$currIP = mysql_real_escape_string($ip);
	$currMAC = mysql_real_escape_string(strtoupper($mac));

	$check_queryMACstored = mysql_query("SELECT id FROM Online_DB WHERE AVR_ID='".$AVR_ID."' AND MAC = '".$currMAC."' LIMIT 1");
	if (mysql_num_rows($check_queryMACstored) == 0) {
	/* MAC not stored yet */
	    /* new Device -> Add MAC with IP and time_offline */
	    $mysql_addMAC = mysql_query("INSERT INTO Online_DB (AVR_ID, MAC, IP, time_offline, last_scan) VALUES ('".$AVR_ID."','".$currMAC."', '".$currIP."', '".$date."', '".$date."')");
	}
	else {
	/* MAC is stored */
	    $check_queryIPstored = mysql_query("SELECT id FROM Online_DB WHERE AVR_ID='".$AVR_ID."' AND MAC = '".$currMAC."' AND IP = '".$currIP."' LIMIT 1");
	    if (mysql_num_rows($check_queryIPstored) == 0) {
	    /* IP not stored yet */
		/* Device have a new IP -> Update IP and time_offline */
		$mysql_updateIP = mysql_query("UPDATE Online_DB SET IP = '".$currIP."', time_offline = '".$date."', last_scan = '".$date."' WHERE AVR_ID = '".$AVR_ID."' AND MAC = '".$currMAC."' LIMIT 1");
	    }
	    else {
	    /* IP is also stored */
		/* Device is still online -> Update offline_time */
		$mysql_updateTime = mysql_query("UPDATE Online_DB SET time_offline = '".$date."', last_scan = '".$date."' WHERE AVR_ID='".$AVR_ID."' AND MAC = '".$currMAC."' AND IP = '".$currIP."' LIMIT 1");
	    }
	}
}

else {
    $output .= 'Bitte w&auml;hlen Sie eine AVR-ID aus:<br /><br />';
    $output .= '<form action="" method="GET" accept-charset="UTF-8"><select name="AVR_ID">';
        $AVR_list = mysql_query("SELECT AVR_ID FROM Online_DB GROUP BY AVR_ID");
        while ($row = mysql_fetch_assoc($AVR_list))
        {
            $safeAVRId = legacy_html_escape($row['AVR_ID']);
            $output .= '<option value="'.$safeAVRId.'">&nbsp;'.$safeAVRId.'&nbsp;</option>';
        }
    $output .= '</select><br /><br /><input type="submit" name="cmdShow" value="Anzeigen"/></form>';
    $output .= '<a href="https://github.com/powtac/Autarc_LAN_User_Stats/"><img style="position: absolute; top: 0; right: 0; border: 0;" src="https://camo.githubusercontent.com/a6677b08c955af8400f44c6298f40e7d19cc5b2d/68747470733a2f2f73332e616d617a6f6e6177732e636f6d2f6769746875622f726962626f6e732f666f726b6d655f72696768745f677261795f3664366436642e706e67" alt="Fork me on GitHub" data-canonical-src="https://s3.amazonaws.com/github/ribbons/forkme_right_gray_6d6d6d.png"></a>';
    $output .= '</body>
    </html>';
    echo $output;

}




?>