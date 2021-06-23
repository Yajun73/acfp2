<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "set_debug_cmdstr":
			$cmd_str 		= $_POST['cmd_str'];
			$ret = ppython("debug::set_debug_cmdstr", $cmd_str);
			echo $ret;
			break;
		default:
			echo "null";
	}

?>