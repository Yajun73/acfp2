<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "btn_test":
			$ret = ppython("pcba_test::btn_test");
			echo json_encode($ret);
		  	break;

	
		default:
			echo "null";
	}

?>