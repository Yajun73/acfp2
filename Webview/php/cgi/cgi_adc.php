<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "get_adc":
			$item 	= $_GET['item'];
			$ret = ppython("adc::get_adc", $item);
			echo $ret;
		  	break;
		default:
			echo "null";
	}
	//echo "100110";
?>