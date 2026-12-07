<?php
header("Content-Type: text/plain");
echo "PHP CGI works\n";
echo "METHOD = " . $_SERVER['REQUEST_METHOD'] . "\n";
echo "QUERY  = " . $_SERVER['QUERY_STRING'] . "\n";
echo "BODY   = " . file_get_contents("php://stdin") . "\n";