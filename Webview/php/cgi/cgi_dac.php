<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "get_dac":
			$item 	= $_GET['item'];
			$ret = ppython("dac::get_dac", $item);
			echo $ret;
			  break;
		case "set_dac":
			$item 		 = $_GET['item'];
			$dac_phy_val = $_GET['dac_phy_val'];
			$ret = ppython("dac::set_dac", $item, $dac_phy_val);
			echo $ret;
			break;
		default:
			echo "null";
	}
?>